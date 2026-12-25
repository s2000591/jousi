#!/usr/bin/env python3
"""Download the explicitly unrestricted isolated-note University of Iowa MIS subset.
Reference recordings stay local in references/ (excluded from git).
Source and permission statement: https://theremin.music.uiowa.edu/MIS.html
"""
import concurrent.futures, hashlib, csv, re, urllib.parse, urllib.request
from pathlib import Path

BASE='https://theremin.music.uiowa.edu/'
OUT=Path('references')
PAGES=[BASE+p for p in ['MIS-Pitches-2012/MISCello2012.html','MIS-Pitches-2012/MISViolin2012.html','MIScello.html','MISviolin.html']]
PICKS=[('C','C2'),('G','G2'),('C','C3'),('D','D3'),('G','G3'),('A','A3'),
       ('D','C4'),('D','D4'),('G','G4'),('A','A4'),('A','C5'),('E','E5'),('E','G5'),('E','A5'),('E','C6')]

def page(url):
    with urllib.request.urlopen(url,timeout=30) as f: html=f.read().decode('latin1')
    links=re.findall(r'href\s*=\s*["\']([^"\']+\.(?:aiff?|wav))["\']',html,re.I)
    links=[p for p in links if '.arco.' in p.lower()]
    if '2012' in url:
        picked=[p for p in links if any(p.endswith(f'.sul{s}.{n}.stereo.aif') for s,n in PICKS)]
    else:
        picked=[]
        for dyn in ['pp','mf','ff']:
            for string in ['G','D']:
                hits=[p for p in links if f'.arco.{dyn}.sul{string}.' in p]
                if hits:picked.append(hits[0])
    return [urllib.parse.urljoin(url,urllib.parse.quote(p,safe='/%')) for p in picked]

def download(url):
    name=urllib.parse.unquote(url.split('/')[-1]); target=OUT/name
    if not target.exists():
        with urllib.request.urlopen(url,timeout=60) as f: data=f.read(15_000_001)
        if len(data)>15_000_000 or data[:4]!=b'FORM':raise ValueError(f'Bad/oversized AIFF: {url}')
        target.write_bytes(data)
    data=target.read_bytes()
    if data[:4]!=b'FORM':raise ValueError(f'Invalid AIFF: {target}')
    print(f'{name}: {len(data):,} bytes',flush=True)
    return dict(file=name,url=url,bytes=len(data),sha256=hashlib.sha256(data).hexdigest())

def main():
    OUT.mkdir(exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        links=sorted(set(sum(pool.map(page,PAGES),[])))
        rows=list(pool.map(download,links))
    with (OUT/'manifest.csv').open('w',newline='',encoding='utf-8') as f:
        writer=csv.DictWriter(f,fieldnames=['file','url','bytes','sha256']);writer.writeheader();writer.writerows(rows)

if __name__=='__main__':main()
