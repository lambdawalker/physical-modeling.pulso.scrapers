#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["numpy>=1.26,<3"]
# ///
"""Reproduce the Surface comparison and a playable two-bar MIDI phrase."""
import base64
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave

import numpy as np

here = Path(__file__).resolve().parent
root = here.parent
sys.path.insert(0, str(root / "tools"))
from measure import spectrum


def midi():
    # At 120 BPM and 500 PPQ one tick is exactly 1 ms. The first CC1
    # silently places the tool, then each ramp crosses the same 100 steps.
    events = [(0, 20, 64), (0, 22, 0), (0, 25, 64), (0, 26, 64)]
    for beat in range(8):
        start = 500 * beat
        for i in range(101):
            x = 112-i if beat % 2 else 12+i
            if beat in (2, 3):
                events.append((start+4*i, 25, 64+round((1 if beat == 2 else -1)*44*i/100)))
            if beat in (4, 5):
                events.append((start+4*i, 26, 64+round((1 if beat == 4 else -1)*63*i/100)))
            events.append((start+4*i, 1, x))
        events.extend([(start+450, 25, 64), (start+450, 26, 64)])
    events.append((4000, 121, 0))
    track = bytearray.fromhex("00 ff 51 03 07 a1 20")
    previous = 0
    for ms, cc, value in events:
        delta = ms - previous
        if delta >= 128:
            track.append(128 | (delta >> 7))
        track.extend([delta & 127, 0xb9, cc, value])
        previous = ms
    track.extend(bytes.fromhex("00 ff 2f 00"))
    return struct.pack(">4sIHHH4sI", b"MThd", 6, 0, 1, 500, b"MTrk", len(track)) + track


def probe(executable, settings):
    command = "".join("%d %d %d %d %d\n" % row for row in settings)
    data = subprocess.check_output([executable], input=command.encode("ascii"))
    return np.frombuffer(data, np.float32).reshape(len(settings), 36000, 2)


def equalize(x):
    return x / np.sqrt(np.mean(x*x, axis=-1, keepdims=True))


def main():
    settings = [(0, 64, 64, 45, 64), (0, 96, 64, 45, 64),
                (1, 64, 64, 45, 64), (1, 64, 127, 45, 64)]
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "surface"
        subprocess.run([os.getenv("CXX", "c++"), "-std=c++20", "-O2", "-fno-fast-math",
                        "-ISource", "-ISource/vendor/pulso/common/include",
                        "tools/surface.cpp", "-o", exe], cwd=root, check=True)
        takes = probe(exe, settings)
        assert np.array_equal(takes[0,:,1], takes[1,:,1])
        assert np.all(takes[:,:4800] == 0)
        # Keep the two dry stems at their original levels for further analysis.
        output = root / "Downloads" / "Surface"
        output.mkdir(parents=True, exist_ok=True)
        np.save(output / "stems.npy", takes)
        mix = takes.sum(axis=2)
        for controls, audio in zip(settings, mix):
            (hz, db), _ = spectrum(audio)
            print(controls, f"{hz:.0f} Hz, {db:.2f} dB contrast")
        for profile in (0, 1):
            grid = [(profile, -1, 64, a, p) for a in range(5, 86, 10)
                    for p in (16, 40, 64, 88, 112)]
            original = probe(exe, grid).sum(axis=2)
            destination = mix[2*profile+1]
            errors = np.sqrt(((equalize(original) - equalize(destination))**2).mean(axis=1))
            print("Closest Classic setting", grid[errors.argmin()], f"relative RMS error {errors.min():.4f}")
        matched = equalize(mix)
        pcm = np.rint(matched * (29000 / abs(matched).max())).astype("<i2")
        with wave.open(str(here / "Surface.wav"), "wb") as audio:
            audio.setparams((1, 2, 48000, 0, "NONE", ""))
            audio.writeframes(pcm.tobytes())
        clips = [base64.b64encode(row.tobytes()).decode() for row in pcm]
        page = (here / "Surface.html.in").read_text(encoding="utf-8")
        (output / "Surco-Listening-Test.html").write_text(
            page.replace("__DATA__", json.dumps(clips)), encoding="utf-8")
    (here / "Surface.mid").write_bytes(midi())


if __name__ == "__main__":
    main()
