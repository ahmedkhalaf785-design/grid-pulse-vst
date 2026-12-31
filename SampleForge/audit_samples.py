#!/usr/bin/env python3
import array
import math
import os
import re
import sys
import wave

ROOT = sys.argv[1] if len(sys.argv) > 1 else "/home/antigravity/grid-pulse-samples"
SR = 44100

wav_files = []
mid_files = []
for dirpath, _, filenames in os.walk(ROOT):
    for f in sorted(filenames):
        if f.endswith(".wav"):
            wav_files.append(os.path.join(dirpath, f))
        elif f.endswith(".mid"):
            mid_files.append(os.path.join(dirpath, f))

print(f"Found {len(wav_files)} WAV files and {len(mid_files)} MIDI files under {ROOT}")

counts = {"01_HOUSE": 0, "02_TECHNO": 0, "03_TRANCE": 0}
seen_names = set()
failures = []
min_rms = 999.0
max_peak = 0.0
max_dc = 0.0
loop_checked = 0

bpm_re = re.compile(r"_(\d{3})bpm")

for path in wav_files:
    rel = os.path.relpath(path, ROOT)
    top = rel.split(os.sep)[0]
    if top in counts:
        counts[top] += 1
    fname = os.path.basename(path)
    if fname in seen_names:
        failures.append(f"DUPLICATE filename: {fname}")
    seen_names.add(fname)

    try:
        with wave.open(path, "rb") as w:
            ch = w.getnchannels()
            sw = w.getsampwidth()
            sr = w.getframerate()
            nf = w.getnframes()
            if ch != 2 or sw != 2 or sr != SR:
                failures.append(f"FORMAT {rel}: ch={ch} sw={sw} sr={sr}")
                continue
            raw = w.readframes(nf)
    except Exception as e:
        failures.append(f"OPEN {rel}: {e}")
        continue

    samples = array.array("h")
    samples.frombytes(raw)
    if sys.byteorder == "big":
        samples.byteswap()
    if len(samples) == 0:
        failures.append(f"EMPTY {rel}")
        continue

    peak_i = 0
    sum_sq = 0.0
    sum_val = 0.0
    for s in samples:
        a = abs(s)
        if a > peak_i:
            peak_i = a
        sum_sq += s * s
        sum_val += s

    peak = peak_i / 32768.0
    rms = math.sqrt(sum_sq / len(samples)) / 32768.0
    mean = abs(sum_val / len(samples)) / 32768.0

    if rms < min_rms:
        min_rms = rms
    if peak > max_peak:
        max_peak = peak
    if mean > max_dc:
        max_dc = mean

    if rms <= 0.008:
        failures.append(f"QUIET {rel}: rms={rms:.5f} peak={peak:.4f}")
    if peak > 0.99:
        failures.append(f"CLIP {rel}: peak={peak:.4f}")
    if mean >= 0.025:
        failures.append(f"DC {rel}: mean={mean:.5f}")

    # Check exact sample-accurate bar length on BPM-labeled rhythmic/melodic loops
    m = bpm_re.search(fname)
    if m and ("01_Drum_Loops" in rel or "03_Melodic_&_Bass_Loops" in rel or "Atmospheres" in rel):
        bpm = int(m.group(1))
        if "Drum_Fills" in rel or "Buildup_Snare_Fills" in rel:
            bars = 1
        elif "/Atmospheres/" in rel:
            bars = 4
        else:
            bars = 2
        expected = round(bars * 4.0 * 60.0 / bpm * SR)
        if abs(nf - expected) > 2:
            failures.append(f"LEN {rel}: frames={nf} expected={expected} (bars={bars} bpm={bpm})")
        loop_checked += 1

# Verify MIDI headers
midi_bad = 0
for mp in mid_files:
    with open(mp, "rb") as f:
        hdr = f.read(4)
    if hdr != b"MThd":
        failures.append(f"MIDI HDR {mp}: {hdr!r}")
        midi_bad += 1

print(f"Counts: {counts} (sum={sum(counts.values())})")
print(f"Checked {loop_checked} BPM-synced loops for exact sample length")
print(f"Stats: min_rms={min_rms:.4f} ({20*math.log10(max(min_rms,1e-7)):.2f} dBFS), max_peak={max_peak:.4f} ({20*math.log10(max(max_peak,1e-7)):.2f} dBFS), max_dc={max_dc:.6f}")

if len(wav_files) != 1000:
    failures.append(f"TOTAL WAV COUNT != 1000 (got {len(wav_files)})")
if counts["01_HOUSE"] != 334 or counts["02_TECHNO"] != 333 or counts["03_TRANCE"] != 333:
    failures.append(f"GENRE COUNT MISMATCH: {counts}")
if len(mid_files) != 30:
    failures.append(f"MIDI COUNT != 30 (got {len(mid_files)})")

if failures:
    print(f"\n[FAIL] {len(failures)} issues found:")
    for msg in failures[:40]:
        print("  -", msg)
    sys.exit(1)

print("\n[PASS] ALL 1,000 WAV SAMPLES + 30 MIDI FILES PASSED EVERY AUDIT CHECK!")
