#!/usr/bin/env python3
"""Renderöi kuuntelunäytteet samples/-kansioon (MP3, 192 kb/s).

  python tools/make_samples.py build/jousi_render samples

Jokainen näyte tasataan kokonaisuutena -21 dBFS RMS -tasoon, joten näytteen
sisäiset voimakkuuserot (esim. dynamiikka) säilyvät. Tarvitsee numpy ja ffmpeg.
Näytteiden sisältö: docs/mittaukset.md.
"""
import argparse, subprocess, tempfile
from pathlib import Path
import numpy as np

SR = 48000
SAMPLES = {
    # nimi: lista jousi_render-ajoja, jotka soitetaan peräkkäin
    'sointu': [['--preset', 'Warm Quartet', '--notes', '48,55,60,64,67', '--stagger', .7, '--hold', 10, '--tail', 4, '--vel', .7]],
    'sello': [['--preset', 'Cello Choir', '--notes', '36,43,52,55', '--stagger', 1.0, '--hold', 11, '--tail', 5, '--vel', .75]],
    'dynamiikka': [['--preset', 'Rosin Close', '--notes', '55', '--hold', 3.5, '--tail', 1.2, '--vel', v] for v in (.2, .6, 1.0)],
    'hartsi': [['--preset', 'Rosin Contact', '--notes', '50', '--hold', 7, '--tail', 2, '--vel', .8],
               ['--preset', 'Fraying Contact', '--notes', '62', '--hold', 7, '--tail', 2, '--vel', .8]],
    # 0.5.0: mitattu runko. Sama fraasi vanhalla (Cello Dark) ja uudella (Cello Solo) soolosellolla.
    'soolo': [['--preset', 'Cello Dark', '--score', 'tools/fraasi.txt', '--tail', 1.5],
              ['--preset', 'Cello Solo', '--score', 'tools/fraasi.txt', '--tail', 2.5]],
    'lasi': [['--preset', 'Glass Bridge', '--notes', '67,74', '--stagger', .5, '--hold', 8, '--tail', 3, '--vel', .7]],
}


def render(binary, wav, args):
    subprocess.run([str(binary), str(wav), '--sr', str(SR)] + [str(a) for a in args], check=True)
    return np.frombuffer(wav.read_bytes()[44:], '<f4').reshape(-1, 2).astype(float)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('binary', type=Path); parser.add_argument('output', type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        for name, runs in SAMPLES.items():
            x = np.concatenate([render(args.binary, Path(d) / 't.wav', run) for run in runs])
            x *= 10 ** (-21 / 20) / np.sqrt((x ** 2).mean())
            x *= min(1, .98 / np.abs(x).max())
            target = args.output / f'jousi-{name}.mp3'
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(SR), '-ac', '2', '-i', '-',
                            '-codec:a', 'libmp3lame', '-b:a', '192k', str(target)], input=x.astype('<f4').tobytes(), check=True)
            print(target, f'{len(x) / SR:.1f} s')


if __name__ == '__main__':
    main()
