#!/usr/bin/env python3
"""Mittaa Jousi-moottorin samoilla tunnusluvuilla kuin vertailuäänitteet.

Renderöi nuotit jousi_render-ohjelmalla väliaikaiskansioon, analysoi ne
analyze_references.py:n measure()-funktiolla ja kirjoittaa CSV:n. Tulostaa
lisäksi ryhmämediaanit vertailuaineiston (docs/reference_metrics.csv) rinnalle
sekä stereo-, taso- ja lineaarisuusmittaukset.

  python tools/measure_engine.py build/jousi_render docs/engine_metrics.csv

Tarvitsee numpy, scipy, ffmpeg ja ffprobe. Äänitiedostoja ei jätetä levylle.
"""
import argparse, csv, collections, importlib.util, subprocess, sys, tempfile
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('analyze_references', HERE / 'analyze_references.py')
ref = importlib.util.module_from_spec(spec); spec.loader.exec_module(ref)

NAMES = ['C', 'Db', 'D', 'Eb', 'E', 'F', 'Gb', 'G', 'Ab', 'A', 'Bb', 'B']
# Soittovoimakkuuden vastaavuus on sopimus, ei mittaus: pp = 0.2, mf = 0.6, ff = 1.0.
DYNAMICS = (('pp', .2), ('mf', .6), ('ff', 1.0))
# Samat sävelalueet kuin vanhemmassa Iowan aineistossa (G- ja D-kieli).
RANGES = {'Cello': (0.0, range(43, 60, 2)), 'Violin': (1.0, range(55, 72, 2))}
STATIC = ['--set', 'attack=0.25', '--set', 'release=0.5']


def note_name(midi):
    return f'{NAMES[midi % 12]}{midi // 12 - 1}'


def render(binary, path, args):
    subprocess.run([str(binary), str(path)] + [str(a) for a in args], check=True)


def read_stereo(path):
    sr, _ = ref.read_audio(path)
    data = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', str(path), '-f', 'f32le', '-acodec', 'pcm_f32le', '-'])
    return sr, np.frombuffer(data, '<f4').reshape(-1, 2).astype(float)


def db(x):
    return 20 * np.log10(max(float(x), 1e-12))


def spectral_rows(binary, tmp):
    rows = []
    for instrument, (body, midis) in RANGES.items():
        for dyn, vel in DYNAMICS:
            for midi in midis:
                path = tmp / f'{instrument}.arco.{dyn}.engine.{note_name(midi)}.stereo.wav'
                render(binary, path, ['--notes', midi, '--vel', vel, '--hold', 4, '--tail', 1,
                                      '--set', f'body={body}'] + STATIC)
                sr, x = ref.read_audio(path)
                row = ref.measure(path, sr, x, ref.pitch_hz(path.name), 'engine')
                row['instrument'] = instrument; row['dynamic'] = dyn
                rows.append(row); path.unlink()
    return rows


def medians(rows, keys):
    groups = collections.defaultdict(list)
    for r in rows:
        groups[(r['instrument'], r['dynamic'])].append(r)
    return {k: [float(np.median([float(r[c]) for r in v])) for c in keys] for k, v in groups.items()}


def preset_table(binary, tmp, names):
    print('\nPresetit, MIDI 55 ja 67, voimakkuus 0.8 (mediaani kahdesta nuotista; taso ja stereo 5 nuotin soinnusta 48-55-60-64-67)')
    print(f'{"preset":<16} {"slope":>6} {"H1-3%":>6} {"H8+%":>6} {"painop.":>7} {"resid%":>7} {"RMS dB":>7} {"huippu":>7} {"L/R-korr":>8}')
    for name in names:
        vals = []
        for midi in (55, 67):
            path = tmp / f'p.arco.x.{note_name(midi)}.stereo.wav'
            render(binary, path, ['--preset', name, '--notes', midi, '--vel', .8, '--hold', 4, '--tail', 1] + STATIC)
            sr, x = ref.read_audio(path)
            vals.append(ref.measure(path, sr, x, ref.pitch_hz(path.name), 'p')); path.unlink()
        m = lambda c: np.median([float(v[c]) for v in vals])
        path = tmp / 'chord.wav'
        render(binary, path, ['--preset', name, '--notes', '48,55,60,64,67', '--vel', .8, '--hold', 8, '--tail', .1, '--set', 'attack=0.25'])
        sr, s = read_stereo(path); s = s[2 * sr:8 * sr]; path.unlink()
        corr = float(np.corrcoef(s[:, 0], s[:, 1])[0, 1])
        print(f'{name:<16} {m("slope_db_oct"):6.1f} {m("first3_pct"):6.1f} {m("partial8plus_pct"):6.2f} {m("centroid_hz"):7.0f} '
              f'{m("off_harmonic_pct"):7.2f} {db(np.sqrt((s**2).mean())):7.1f} {np.abs(s).max():7.3f} {corr:8.2f}')


def linearity(binary, tmp):
    """Sama sointu kahdella gain-arvolla. Pienen gainin ajo on lineaarinen vertailu.
    Rajoitin saa muuttaa tasoa hitaasti: jokaiseen 10 ms:n ikkunaan sovitetaan oma
    kerroin, ja vasta sen jälkeen jäljelle jäävä ero on aaltomuodon säröä."""
    print('\nLähtöaste, gain 0.65 verrattuna gain 0.1 -ajoon (life = vibrato = wildness = grain = 0, voimakkuus 0.8)')
    print(f'  {"":<11} {"huippu":>7} {"tasonpudotus dB":>16} {"vaihtelu dB":>12} {"särö %":>8}')
    for label, notes in (('1 nuotti', '55'), ('3 nuottia', '48,55,64'), ('6 nuottia', '43,48,55,60,64,67'),
                         ('12 nuottia', '36,43,48,52,55,59,60,62,64,67,71,72')):
        out = []
        for gain in (.1, .65):
            path = tmp / 'lin.wav'
            render(binary, path, ['--notes', notes, '--vel', .8, '--hold', 3, '--tail', .1, '--set', f'gain={gain}',
                                  '--set', 'life=0', '--set', 'vibrato=0', '--set', 'wildness=0', '--set', 'grain=0', '--set', 'attack=0.1'])
            sr, s = read_stereo(path); out.append(s[sr:3 * sr, 0] / gain); path.unlink()
        n = sr // 100
        a = out[0][:len(out[0]) // n * n].reshape(-1, n); b = out[1][:a.size].reshape(-1, n)
        gains = (a * b).sum(axis=1) / (a * a).sum(axis=1)
        resid = b - gains[:, None] * a
        print(f'  {label:<11} {np.abs(out[1] * .65).max():7.3f} {db(np.median(gains)):16.2f} {db(gains.max()) - db(gains.min()):12.2f} '
              f'{100 * np.sqrt((resid**2).mean() / (b**2).mean()):8.3f}')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('binary', type=Path); parser.add_argument('output', type=Path, nargs='?')
    parser.add_argument('--quick', action='store_true', help='vain vertailutaulukko')
    args = parser.parse_args()
    keys = ['slope_db_oct', 'first3_pct', 'partial8plus_pct', 'centroid_hz', 'off_harmonic_pct']
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        rows = spectral_rows(args.binary, tmp)
        if args.output:
            with args.output.open('w', newline='', encoding='utf-8') as f:
                w = csv.DictWriter(f, fieldnames=rows[0].keys()); w.writeheader(); w.writerows(rows)
        engine = medians(rows, keys)
        refrows = [r for r in csv.DictReader((HERE.parent / 'docs' / 'reference_metrics.csv').open()) if r['segment'] != 'single']
        reference = medians(refrows, keys)
        print('Mediaanit: vertailuäänite (vanhempi Iowan aineisto) / moottori')
        print(f'{"":<12} {"slope dB/okt":>15} {"H1-3 %":>13} {"H8+ %":>13} {"painopiste Hz":>15} {"jäännös %":>13}')
        for inst in RANGES:
            for dyn, _ in DYNAMICS:
                a, b = reference[(inst, dyn)], engine[(inst, dyn)]
                print(f'{inst:<7} {dyn:<4} ' + ' '.join(f'{x:6.1f} /{y:6.1f}' if i != 3 else f'{x:7.0f} /{y:6.0f}' for i, (x, y) in enumerate(zip(a, b))))
        if not args.quick:
            import re
            text = (HERE.parent / 'include' / 'jousi' / 'Presets.hpp').read_text(encoding='utf-8')
            names = re.findall(r'\{"([^"]+)",\s*\{', text)
            preset_table(args.binary, tmp, names)
            linearity(args.binary, tmp)


if __name__ == '__main__':
    sys.exit(main())
