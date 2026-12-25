"""Iowa MIS, selected isolated notes for body and pluck measurements."""
import concurrent.futures
import re
import urllib.parse
import urllib.request
from fetch_references import download, BASE, OUT

def collect():
    for instrument, notes in [('Viola','C3 E3 G3 B3 D4 F4 A4 C5'),('DoubleBass','E1 A1 C2 D2 F2 G2 B2 D3')]:
        url=BASE+'MIS-Pitches-2012/MIS'+instrument+'2012.html'
        with urllib.request.urlopen(url,timeout=30) as f:
            links=re.findall('href="([^"]+aif)"',f.read().decode('latin1'))
        for mode in ('arco','pizz'):
            for note in notes.split():
                match=next((x for x in links if '.'+mode+'.' in x and x.endswith('.'+note+'.stereo.aif')),None)
                if match:
                    yield urllib.parse.urljoin(url,urllib.parse.quote(match))

if __name__=='__main__':
    OUT.mkdir(exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for job in [pool.submit(download,url) for url in collect()]:
            if job.exception(): print(job.exception())
