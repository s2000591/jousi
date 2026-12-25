#!/usr/bin/env python3
"""Measure isolated, named instrument notes. No audio or waveform is exported.
Requires numpy, scipy, ffmpeg, ffprobe. Use only appropriately licensed recordings.
"""
import argparse, csv, json, math, re, subprocess
from pathlib import Path
import numpy as np
from scipy import signal, ndimage

def pitch_hz(name):
    m = re.search(r'\.([A-G])([b#]?)(-?\d+)\.', name)
    if not m:
        raise ValueError(f'No note token in {name}')
    note, acc, octave = m.groups()
    midi = 12*(int(octave)+1)+dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)[note]+{'':0,'b':-1,'#':1}[acc]
    return 440*2**((midi-69)/12)

def read_audio(path):
    meta=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','a:0','-show_entries','stream=sample_rate,channels','-of','json',str(path)]))['streams'][0]
    sr=int(meta['sample_rate']); ch=int(meta['channels'])
    data=subprocess.check_output(['ffmpeg','-v','error','-i',str(path),'-map','0:a:0','-f','f32le','-acodec','pcm_f32le','-'])
    x=np.frombuffer(data,'<f4').reshape(-1,ch).astype(float)
    # First channel, not a stereo sum: avoids destructive microphone interference.
    return sr,x[:,0]

def measure(path, sr, x, nominal, label):
    nwin=round(sr*.085); hop=round(sr*.025)
    if len(x)<nwin: raise ValueError('Too short')
    segments=np.lib.stride_tricks.sliding_window_view(x,nwin)[::hop]
    rms=np.sqrt(np.mean(segments**2,axis=1)); active=rms>max(rms)*.18
    inds=np.flatnonzero(active)
    if len(inds)<6: raise ValueError('Insufficient active frames')
    sustain=inds[len(inds)//4:3*len(inds)//4]
    win=signal.windows.hann(nwin,sym=False)
    nfft=2**math.ceil(math.log2(nwin*4))
    freq=np.fft.rfftfreq(nfft,1/sr)
    db=lambda x: 10*np.log10(max(1e-18,x))
    rows=[]
    for i in sustain:
        p=abs(np.fft.rfft(segments[i]*win,nfft))**2
        # Harmonic summation over first 10 partials; known nominal note prevents octave traps.
        candidates=nominal*2**(np.arange(-95,96,2)/1200)
        scores=np.array([sum(np.interp(f*np.arange(1,11),freq,np.sqrt(p))/np.sqrt(np.arange(1,11))) for f in candidates])
        f0=candidates[scores.argmax()]
        limit=min(12000,sr/2-100); harm=np.arange(1,int(limit/f0)+1)
        centers=harm*f0; mask=np.zeros(len(freq),bool); powers=[]
        for c in centers:
            # Tolerate vibrato/windowing; cap to keep adjacent harmonics separate.
            radius=min(.35*f0,max(2.2*sr/nwin,c*.012))
            here=abs(freq-c)<radius; mask|=here
            powers.append(p[here].sum())
        valid=(freq>max(35,.5*f0))&(freq<limit)
        hp=np.array(powers); total=p[valid].sum(); residual=p[valid&~mask].sum()
        centroid=(p[valid]*freq[valid]).sum()/max(total,1e-18)
        # Relative harmonic groups; fit only partials 1..16.
        k=harm[:16]; loga=10*np.log10(np.maximum(hp[:16],1e-18))
        slope=np.polyfit(np.log2(k),loga,1)[0] if len(k)>2 else float('nan')
        rows.append([1200*np.log2(f0/nominal),residual/max(total,1e-18),centroid,slope,
                     hp[:3].sum()/max(hp.sum(),1e-18),hp[7:].sum()/max(hp.sum(),1e-18)])
    a=np.array(rows)
    steady=np.median(rms[sustain])
    attack10=np.flatnonzero(rms>steady*.1)[0]
    attack70=np.flatnonzero(rms>steady*.7)[0]
    return dict(file=path.name,segment=label,instrument=path.name.split('.')[0],dynamic=next((v for v in ['pp','mf','ff','p','f'] if '.'+v+'.' in path.name),'unknown'),sr=sr,
                seconds=round(len(x)/sr,3),nominal_hz=round(nominal,3),rms_dbfs=round(db(np.median(rms[sustain]**2)),2),
                pitch_offset_cents=round(float(np.median(a[:,0])),2),pitch_p10_p90_cents=round(float(np.percentile(a[:,0],90)-np.percentile(a[:,0],10)),2),
                off_harmonic_pct=round(float(np.median(a[:,1])*100),3),centroid_hz=round(float(np.median(a[:,2])),1),
                slope_db_oct=round(float(np.median(a[:,3])),2),first3_pct=round(float(np.median(a[:,4])*100),2),
                partial8plus_pct=round(float(np.median(a[:,5])*100),2),attack_ms=round((attack70-attack10)*hop/sr*1000,1))

def split_group(path, sr, x):
    # Older recordings contain isolated chromatic notes separated by long gaps.
    # Infer pitch from autocorrelation around the filename range, not segment order.
    name=path.name
    m=re.search(r'\.([A-G][b#]?\d)([A-G][b#]?\d)?\.aiff$',name)
    if not m or not m.group(2):
        return [(x,pitch_hz(name),'single')]
    lo,hi=[pitch_hz('.'+m.group(i)+'.') for i in (1,2)]
    n=round(sr*.02); rms=np.sqrt(np.mean(x[:len(x)//n*n].reshape(-1,n)**2,axis=1))
    active=ndimage.binary_closing(rms>max(rms)*.018,structure=np.ones(16))
    edges=np.flatnonzero(np.diff(np.r_[False,active,False]))
    result=[]
    for a,b in zip(edges[::2],edges[1::2]):
        if b-a<25: continue
        chunk=x[max(0,a*n-n*4):min(len(x),b*n+n*4)]
        center=chunk[len(chunk)//3:len(chunk)//3+round(sr*.25)]
        if len(center)<round(sr*.1):continue
        center=center-np.mean(center)
        ac=signal.correlate(center,center,method='fft')[len(center)-1:]
        imin=max(2,int(sr/(hi*1.07))); imax=min(len(ac)-1,int(sr/(lo*.94)))
        peaks,_=signal.find_peaks(ac[imin:imax])
        if not len(peaks): continue
        candidates=peaks+imin
        # Prefer shorter period among similarly strong autocorrelation peaks.
        strongest=max(ac[candidates]); plausible=candidates[ac[candidates]>=strongest*.93]
        lag=min(plausible)
        if ac[lag]<.25*ac[0]: continue
        # Lag interpolation limits high-note quantization bias.
        denom=ac[lag-1]-2*ac[lag]+ac[lag+1]
        correction=.5*(ac[lag-1]-ac[lag+1])/denom if denom else 0
        actual=sr/(lag+correction)
        midi=round(69+12*np.log2(actual/440)); nominal=440*2**((midi-69)/12)
        if not lo*.99<=nominal<=hi*1.01:continue
        result.append((chunk,nominal,f'{a*n/sr:.2f}s MIDI{midi}'))
    return result

def main():
    parser=argparse.ArgumentParser(description=__doc__); parser.add_argument('directory',type=Path);parser.add_argument('output',type=Path)
    args=parser.parse_args(); rows=[]
    for path in sorted(args.directory.rglob('*')):
        if path.suffix.lower() not in ('.aif','.aiff','.wav','.flac'):continue
        try:
            sr,x=read_audio(path)
            groups=split_group(path,sr,x) if path.suffix=='.aiff' else [(x,pitch_hz(path.name),'single')]
            for chunk,nominal,label in groups:
                rows.append(measure(path,sr,chunk,nominal,label)); print(rows[-1],flush=True)
        except (ValueError,subprocess.CalledProcessError) as e: print(f'SKIP {path.name}: {e}',flush=True)
    if not rows: raise SystemExit('No measurable notes')
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with args.output.open('w',newline='',encoding='utf-8') as f:
        writer=csv.DictWriter(f,fieldnames=rows[0].keys());writer.writeheader();writer.writerows(rows)
if __name__=='__main__':main()
