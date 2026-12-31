# GRID PULSE — Club Synth + FX Rack (VST3)

A JUCE 9 (C++20) all-in-one **Trance, House & Tech House** synthesizer and club FX rack designed for **FL Studio on Windows (64-bit)** with native **Arturia MiniLab 3** control.

![GRID PULSE UI](docs/grid-pulse-ui.png)

## Quick Install on Windows (FL Studio)

1. Go to the **Releases** page of this repository and download **`GridPulse-Windows-VST3.zip`**.
2. Extract the zip file.
3. Double-click **`install_windows.bat`** (grants admin rights to copy `Grid Pulse.vst3` into `C:\Program Files\Common Files\VST3\`, and optionally patches FL Studio's MiniLab 3 script).
4. In FL Studio, open **Options → Manage plugins → Find installed plugins**, then add **Grid Pulse** from the Channel Rack.

*(A standalone **`Grid Pulse.exe`** is also included in the zip if you want to jam without opening FL Studio.)*

## Arturia MiniLab 3 Mapping

GRID PULSE auto-maps **both** Arturia/User Mode and FL Studio DAW Mode (`Shift + Pad 3`) right out of the box:

| MiniLab 3 Control | Parameter | Arturia / User CC | DAW Mode CC | FL Studio Param Index |
| :--- | :--- | :---: | :---: | :---: |
| **Knob 1** | Cutoff | CC 74 | CC 86 | `0` |
| **Knob 2** | Resonance | CC 71 | CC 87 | `1` |
| **Knob 3** | Filter Env | CC 76 | CC 89 | `2` |
| **Knob 4** | Decay | CC 77 | CC 90 | `3` |
| **Knob 5** | Shape | CC 93 | CC 110 | `4` |
| **Knob 6** | Detune | CC 18 | CC 111 | `5` |
| **Knob 7** | Warmth | CC 19 | CC 116 | `6` |
| **Knob 8** | Club Pump | CC 16 | CC 117 | `7` |
| **Fader 1** | Sub Level | CC 82 | CC 14 | `8` |
| **Fader 2** | Reverb | CC 83 | CC 15 | `9` |
| **Fader 3** | Delay | CC 85 | CC 30 | `10` |
| **Fader 4** | Output | CC 17 | CC 31 | `11` |

- **Right-click any knob** inside GRID PULSE to trigger **MIDI Learn**, clear its CC, or reset it to default.
- Click **`MINILAB`** in the header to view the mapping chart, toggle Auto-Map, or switch between **Absolute** and **Relative2** encoder mode.
- Double-click any knob to reset it; hold **`Shift`** while dragging for fine adjustment.

## 24 Included Factory Presets

- **Trance (8)**: Uplifting Supersaw, Euphoric Pluck, Psy Rolling Bass, Cathedral Pad, Acid 303 Squelch, Big Room Anthem, Progressive Arp, Dream Sub Lead
- **House (8)**: Classic M1 Organ, Deep Chord Stab, Piano House Lead, Warm Sub Bass, Disco Funk Synth, Soulful Pad Swell, Jackin Organ Bass, Ibiza Sunset Pluck
- **Tech House (8)**: Rolling Sub Bass, Dirty Donk Bass, Minimal Perc Stab, Dark Warehouse Lead, Vocal-Style Chop, Peak-Time Siren, Rubber Groove Bass, Afterhours Hypno

## 1,000 Club Samples Pack (House · Techno · Trance)

Inspired by the EvoSounds workflow (*Exploration Vol. 2*, *Paradox*, *Deceiver*, *Papi Trance*), **`SampleForge/`** generates **1,000 stereo 44.1 kHz / 16-bit WAV samples** (334 House, 333 Techno, 333 Trance) + **30 key/BPM-labeled MIDI files**:

- **Download:** Grab all 4 genre ZIP archives from the **`samples-v1.0.0`** GitHub Release.
- **Guide:** See [docs/EVOSOUNDS_MANEUVER_GUIDE.md](docs/EVOSOUNDS_MANEUVER_GUIDE.md) for macro recipes, drum-stem layering, and FL Studio Browser import instructions.
- **Regenerate from source:**

```bash
g++ -O3 -std=c++20 -pthread SampleForge/main.cpp -o sample_forge
./sample_forge ./grid-pulse-samples
```

## Building the VST3 from Source

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DGRIDPULSE_BUILD_VERIFIER=ON
cmake --build build --config Release --target GridPulse_VST3 GridPulse_Standalone GridPulseVerifier
```

On Windows with Visual Studio 2022:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DGRIDPULSE_BUILD_VERIFIER=ON
cmake --build build --config Release --target GridPulse_VST3 GridPulse_Standalone GridPulseVerifier
```
