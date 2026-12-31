# EvoSounds Sound Design & Maneuver Guide (House · Techno · Trance)

Learned from **EvoSounds** (*Exploration Vol. 2 — Melodic House*, *Paradox* Techno series, *Deceiver* Tech House series, and *Papi Trance* Eurodance/Trance series) and adapted into **GRID PULSE** + this **1,000-sample library**.

---

## 1. What Makes the EvoSounds Workflow Work So Well

On [evosounds.com/melodichouseserumpresets](https://www.evosounds.com/melodichouseserumpresets), every flagship pack follows five deliberate engineering choices:

1. **Prefix-coded patch taxonomy for fast browsing**
   - `BA -` (Bass): Moog swells, deep subs, FM knock basses, rolling 16th psy/trance basses
   - `CH -` (Chords): Warm analog chords (*Matriarch*-style), deep minor-9th stabs, M1 organs
   - `PL -` (Plucks): Nostalgic melodic house plucks, glassy FM bells, trance arps
   - `LD -` (Leads): EVO saws, euphoric anthem supersaws, warehouse leads
   - `STAB -` (Stabs): Classic 90s rave & warehouse hits
   - `EC -` (EarCandy): Whistles, vocal-formant chops, modular glitched accents
2. **Pre-programmed modulations ("Swiss Knife" macros)**
   - Rather than static presets, EvoSounds wires **4 macros / mod-wheel** on every patch so one sound morphs cleanly across intro → buildup → drop → breakdown.
   - In **GRID PULSE**, these macros map directly to your **Arturia MiniLab 3** knobs (`Cutoff`, `Resonance`, `Filter Env`, `Decay`, `Shape`, `Detune`, `Warmth`, `Club Pump`) and faders (`Sub Level`, `Reverb`, `Delay`, `Output`).
3. **Stemmed drum architecture (not just one flat loop)**
   - Every groove is broken into mix-ready stems so you layer only what your track needs:
     - `Full_Drum_Loops` → instant sketch inspiration
     - `Top_Loops` → hats + clap without kick clash
     - `Shaker_&_Hat_Loops` / `Offbeat_909_Hat_Loops` → groove glue & forward motion
     - `Perc_&_Groove_Loops` / `Industrial_Perc_Loops` → human swing or modular texture
     - `Rumble_Kick_Loops` (Techno) → reverb → LP filter → overdrive → sidechain pump
     - `Drum_Fills` / `Buildup_Snare_Fills` → 1-bar tension transitions into the drop
4. **Key + BPM labeling & headroom-safe mastering**
   - Every tonal loop, kick, atmosphere, and one-shot carries exact **BPM** and **musical key** (`Am`, `Cm`, `Dm`, `Em`, `Fm`, `Gm`, `F#m`, `Bbm`, `C#m`, `G#m`).
   - All **1,000 WAVs** are rendered **44.1 kHz / 16-bit Stereo**, DC-blocked, **mono below 140 Hz**, peak-limited at **`-0.5 dBFS`**, and rendered **2-pass wrap-around** so delay, reverb, and rumble tails loop seamlessly in FL Studio.
5. **Genre-specific "Maneuver" Recipes**

---

## 2. Recreating the Signature Sounds in GRID PULSE / Serum

### A. Melodic House (*Exploration Vol. 2* — Lane 8, Yotto, Ben Böhmer, Luttrell) — `122–126 BPM`
- **Moog Swell Bass (`BA - MoogSwell`)**: Engine `SAW` (`1V` + `SUB 68%`), `CUTOFF 320 Hz`, `ENV AMT +45%`, `DECAY 240 ms`, `WARMTH 35%`, `PUMP 45%`. Automate `CUTOFF` up from `220 Hz → 2.4 kHz` entering the drop.
- **Nostalgic Pluck (`PL - Nostalgic`)**: Engine `SAW` or `FM`, `DECAY 180 ms`, `CUTOFF 680 Hz`, `ENV AMT +72%`, dotted-1/8th `DELAY 42%`, `HALL` reverb `44%` with `LO CUT 340 Hz` so the tail never muddies the bass.
- **Matriarch Chords (`CH - Matriarch`)**: Use minor-7th/minor-9th MIDI clips (`04_MIDI_&_GUIDE/MIDI/01_HOUSE/`). Layer with **`01_HOUSE/05_FX_&_Atmospheres/Atmospheres`** 4-bar key-matched pad drone low in the mix (`-16 dB`).
- **Groove Tip**: Dial **54–57% swing** in FL Studio's Channel Rack and layer `GP_HSE_SHK_*` shakers slightly behind your offbeat open hat.

### B. Modern & Melodic Techno (*Paradox* — Adam Beyer, Space 92, Maddix, Enrico Sangiuliano) — `130–136 BPM`
- **Warehouse Rumble Kick (`RUM`)**: Drop any `GP_TCH_RUM_*_132bpm_*.wav` loop directly onto the mixer — it already contains the tight punch kick + reverb-saturated, 140 Hz low-passed, quarter-note sidechained rumble tail.
- **Acid 303 Squelch (`ACID`)**: Engine `SAW` (`1V`), `GLIDE 35–48 ms`, `CUTOFF 420 Hz`, `RESO 72%`, `ENV AMT +86%`, `WARMTH 58%`. Perform live with **MiniLab 3 Knob 1 (`CUTOFF`)** and **Knob 2 (`RESO`)**.
- **Peak-Time Rave Stab (`STAB`)**: Engine `FM` or `SAW 7V`, short `DECAY 170 ms`, `PUNCH 55%`, `PLATE` reverb `36%`. High-pass at `220 Hz` so the rumble kick owns the sub.

### C. Uplifting & Eurodance Trance (*Papi Trance* — Marlon Hoffstadt, DJ Heartstring, classic 138 BPM) — `136–142 BPM`
- **Rolling 138 BPM Bass (`BA - Roll138`)**: Classic offbeat 3-16th pattern (skip the downbeat where the kick hits!). Engine `SAW` (`1V` + `SUB 65%`), `CUTOFF 290 Hz`, `DECAY 110 ms`, `PUMP 65%`.
- **Anthem 7-Voice Supersaw (`CH - AnthemSaw` / `LD - UpliftSaw`)**: Engine `SAW` (`7V`), `DETUNE 72–88%`, `WIDTH 155%`, `HALL` reverb `50%`, `DELAY 34%`, `PUMP 70%`.
- **Buildup Maneuver**: Stack a `GP_TRN_FIL_*` accelerating snare fill + `GP_TRN_UPL_*` 2-bar noise uplifter while sweeping **MiniLab 3 Knob 1 (`CUTOFF`)** open and **Fader 2 (`REVERB`)** up, then snap both back on bar 1 of the drop!

---

## 3. Exact 1,000-Sample Pack Breakdown

| Genre | Drum Loops | Drum One-Shots | Melodic & Bass Loops | Synth One-Shots | FX & Atmospheres | Total WAVs |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **`01_HOUSE`** *(122–126 BPM)* | 70 | 100 | 64 | 60 | 40 | **334** |
| **`02_TECHNO`** *(130–136 BPM)* | 70 | 100 | 63 | 60 | 40 | **333** |
| **`03_TRANCE`** *(136–142 BPM)* | 70 | 100 | 63 | 60 | 40 | **333** |
| **TOTAL** | **210** | **300** | **190** | **180** | **120** | **1,000** |

*Plus bonus `04_MIDI_&_GUIDE/` containing **30 key- & BPM-labeled `.mid` files** (10 per genre) and `SAMPLE_CATALOG.csv`.*

---

## 4. Importing into FL Studio

1. Download and extract the 4 ZIP archives from the **`samples-v1.0.0`** GitHub Release into one folder, e.g.:
   `C:\Users\<YourName>\Documents\Image-Line\FL Studio\Audio\GridPulse_Samples\`
2. In FL Studio: **Options → File settings → Browser extra search folders**, add that folder.
3. All **1,000 WAVs** and **30 MIDIs** appear immediately in the FL Studio Browser organized by genre and category. Drag loops onto the Playlist (enable *Stretch* or match the project BPM in the filename) and drag `.mid` files straight onto **GRID PULSE**!
