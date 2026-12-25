"""Estimate broad harmonic envelopes and pluck decay from isolated Iowa notes."""
from pathlib import Path
import subprocess
import numpy as np

def measure(instrument,mode):
    bands=np.array([60,120,240,480,960,1920,3840,7680])
    rows=[]
    for f in sorted(Path('references').glob(instrument+'.'+mode+'.ff.*.stereo.aif')):
        x=np.frombuffer(subprocess.check_output(['ffmpeg','-v','error','-i',str(f),'-ac','1','-ar','24000','-f','f32le','-']),'<f4')
        env=np.sqrt(np.mean(x[:len(x)//240*240].reshape(-1,240)**2,axis=1))
        onset=np.argmax(env>env.max()*.12)
        start=onset+(25 if mode=='arco' else 0)
        y=x[start*240:(start+65)*240]
        spec=abs(np.fft.rfft(y*np.hanning(len(y))))
        hz=np.fft.rfftfreq(len(y),1/24000)
        power=np.array([np.sum(spec[(hz>h/1.4142)&(hz<=h*1.4142)]**2) for h in bands])
        end=np.where(env>env.max()*.1)[0][-1]
        rows.append([*list(10*np.log10(1.e-12+power/power.max())),(end-onset)*.01])
    print(instrument,mode,len(rows),np.round(np.median(rows,axis=0),2))

for instrument in ['Viola','Bass']:
    for mode in ['arco','pizz']:
        measure(instrument,mode)
