#include "MelodicAndFx.h"
#include "MidiWriter.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

struct SampleJob
{
    int index = 0;
    sf::Genre genre = sf::Genre::House;
    std::string genreDir;
    std::string categoryDir;
    std::string subDir;
    std::string filename;
    int bpm = 0;          // 0 for non-tempo one-shots
    std::string keyLabel; // "-" if atonal
    int kind = 0;         // 0=drumLoop, 1=rumbleLoop, 2=kick, 3=clap, 4=snare, 5=chat, 6=ohat/ride, 7=perc, 8=melLoop, 9=synthShot, 10=fx
    int subType = 0;
    int bars = 2;
    int keyIdx = 0;
    uint64_t seed = 1;
};

static std::string pad2 (int n)
{
    std::ostringstream oss;
    oss << std::setw (2) << std::setfill ('0') << n;
    return oss.str();
}

static void generateAllMidi (const fs::path& midiRoot)
{
    using namespace sf;
    const int ppq = 480;
    const int step = ppq / 4; // 120 ticks per 16th

    for (int g = 0; g < 3; ++g)
    {
        const char* gPrefix = (g == 0) ? "GP_HSE" : (g == 1 ? "GP_TCH" : "GP_TRN");
        const int bpms[3] = { 124, 132, 138 };
        const int bpm = bpms[g];
        const char* subFolder = (g == 0) ? "01_HOUSE" : (g == 1 ? "02_TECHNO" : "03_TRANCE");

        for (int i = 0; i < 10; ++i)
        {
            const auto& key = kClubKeys[static_cast<size_t> (i)];
            std::vector<MidiNoteEvent> notes;
            std::string label;

            if (i < 3) // Bassline (2 bars)
            {
                label = "BA_Groove_" + pad2 (i + 1);
                for (int s = 0; s < 32; ++s)
                {
                    const int m = s % 16;
                    bool on = false;
                    if (g == 2) on = (m % 4 != 0);
                    else if (g == 0) on = (m == 0 || m == 3 || m == 6 || m == 8 || m == 11 || m == 14);
                    else on = (m % 4 != 0) || (m == 14);
                    if (! on) continue;
                    const int deg = (s < 16) ? 0 : ((i == 1) ? 5 : 6);
                    const uint8_t n = static_cast<uint8_t> (key.rootMidi - 12 + key.minorIntervals[deg % 7] + (m == 15 ? 7 : 0));
                    notes.push_back ({ s * step, static_cast<int> (step * 0.8), n, static_cast<uint8_t> (m % 4 == 0 ? 114 : 96) });
                }
            }
            else if (i < 6) // Chord Progression (4 bars)
            {
                label = "CH_Progression_" + pad2 (i - 2);
                const int progs[3][4] = { { 0, 5, 3, 6 }, { 0, 0, 5, 4 }, { 0, 5, 6, 4 } };
                for (int bar = 0; bar < 4; ++bar)
                {
                    const int d = progs[i - 3][bar];
                    const int root = key.rootMidi + key.minorIntervals[d % 7];
                    const int chord[4] = { root, root + 3, root + 7, root + (g == 0 ? 10 : 12) };
                    for (int c = 0; c < 4; ++c)
                        notes.push_back ({ bar * ppq * 4, ppq * 4 - 20, static_cast<uint8_t> (chord[c]), 92 });
                }
            }
            else if (i < 8) // Arp / Acid sequence (2 bars)
            {
                label = (g == 1 ? "ACID_Seq_" : "ARP_Spark_") + pad2 (i - 5);
                static constexpr int arp[8] = { 0, 2, 4, 7, 4, 2, 6, 4 };
                for (int s = 0; s < 32; ++s)
                {
                    const int deg = ((s < 16) ? 0 : 5) + arp[s % 8];
                    const uint8_t n = static_cast<uint8_t> (key.rootMidi + 12 + key.minorIntervals[deg % 7] + (deg / 7) * 12);
                    notes.push_back ({ s * step, static_cast<int> (step * 0.72), n, static_cast<uint8_t> (s % 4 == 0 ? 108 : 84) });
                }
            }
            else // Lead hook (2 bars)
            {
                label = "LD_Hook_" + pad2 (i - 7);
                const int motif[8] = { 0, 2, 4, 5, 4, 2, 1, 4 };
                for (int s = 0; s < 32; ++s)
                {
                    const int m = s % 16;
                    if (! (m == 0 || m == 3 || m == 6 || m == 8 || m == 10 || m == 12 || m == 14)) continue;
                    const int deg = ((s < 16) ? 0 : 5) + motif[(s / 2) % 8];
                    const uint8_t n = static_cast<uint8_t> (key.rootMidi + 12 + key.minorIntervals[deg % 7] + (deg / 7) * 12);
                    notes.push_back ({ s * step, static_cast<int> (step * 1.5), n, 102 });
                }
            }

            const std::string fname = std::string (gPrefix) + "_MIDI_" + label + "_" + std::to_string (bpm) + "bpm_" + key.name + ".mid";
            writeMidiFile (midiRoot / subFolder / fname, notes, bpm, ppq);
        }
    }
}

static std::vector<SampleJob> buildJobList()
{
    std::vector<SampleJob> jobs;
    jobs.reserve (1000);
    uint64_t seedCounter = 20261231001ULL;

    auto nextSeed = [&]() { return (seedCounter += 7919ULL); };

    auto addJob = [&] (sf::Genre g, const char* gDir, const char* cDir, const char* sDir,
                       const std::string& fname, int bpm, const std::string& keyLabel,
                       int kind, int subType, int bars, int keyIdx)
    {
        SampleJob j;
        j.index = static_cast<int> (jobs.size()) + 1;
        j.genre = g;
        j.genreDir = gDir;
        j.categoryDir = cDir;
        j.subDir = sDir;
        j.filename = fname;
        j.bpm = bpm;
        j.keyLabel = keyLabel;
        j.kind = kind;
        j.subType = subType;
        j.bars = bars;
        j.keyIdx = keyIdx;
        j.seed = nextSeed();
        jobs.push_back (std::move (j));
    };

    static constexpr const char* kHouseBassNames[6]   = { "MoogSwell", "DeepSub", "FMKnock", "VelvetSaw", "WarmRoller", "ClubBounce" };
    static constexpr const char* kHouseChordNames[4]  = { "Matriarch", "DeepMin9", "M1Organ", "SunsetStab" };
    static constexpr const char* kHouseArpNames[4]    = { "Avalanche", "Nostalgic", "LaneFlow", "Shimmer" };
    static constexpr const char* kHouseLeadNames[4]   = { "EVOSaw", "HomeIn", "SoulHook", "Voyage" };

    static constexpr const char* kTechBassNames[6]    = { "Roller16", "SubRum", "DarkFM", "ReeseCut", "Warehouse", "DriveSub" };
    static constexpr const char* kTechAcidNames[4]    = { "Acid303", "PhrygSeq", "Squelch", "HypnoLine" };
    static constexpr const char* kTechStabNames[4]    = { "RaveStab", "DarkChord", "IronHit", "Warehouse" };
    static constexpr const char* kTechLeadNames[4]    = { "PeakSaw", "SpaceFM", "Titan", "Siren" };

    static constexpr const char* kTranceBassNames[6]  = { "Roll138", "PsySub", "Euphoric", "Offbeat90s", "Triplet", "DriveSaw" };
    static constexpr const char* kTranceArpNames[4]   = { "StarSpark", "Euphoria", "Cathedral", "SkySeq" };
    static constexpr const char* kTranceChordNames[4] = { "AnthemSaw", "SuperPad", "BigRoom", "Rave90s" };
    static constexpr const char* kTranceLeadNames[4]  = { "UpliftSaw", "EuroHook", "Horizon", "DreamLead" };

    // ==================== 1. HOUSE (334) ====================
    {
        const auto g = sf::Genre::House; const char* gd = "01_HOUSE";
        const int bpms[3] = { 122, 124, 126 };
        for (int i = 0; i < 20; ++i) addJob (g, gd, "01_Drum_Loops", "Full_Drum_Loops", "GP_HSE_DRL_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm.wav", bpms[i%3], "-", 0, 0, 2, i%10);
        for (int i = 0; i < 16; ++i) addJob (g, gd, "01_Drum_Loops", "Top_Loops", "GP_HSE_TOP_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm.wav", bpms[i%3], "-", 0, 1, 2, i%10);
        for (int i = 0; i < 14; ++i) addJob (g, gd, "01_Drum_Loops", "Shaker_&_Hat_Loops", "GP_HSE_SHK_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm.wav", bpms[i%3], "-", 0, 2, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "01_Drum_Loops", "Perc_&_Groove_Loops", "GP_HSE_PRC_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm.wav", bpms[i%3], "-", 0, 3, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "01_Drum_Loops", "Drum_Fills", "GP_HSE_FIL_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm.wav", bpms[i%3], "-", 0, 4, 1, i%10);

        for (int i = 0; i < 24; ++i) { const auto& k = sf::kClubKeys[i%10]; std::string kn = sf::noteNameOnly(k.rootMidi); addJob (g, gd, "02_Drum_OneShots", "Kicks", "GP_HSE_KCK_" + pad2(i+1) + "_" + kn + ".wav", 0, kn, 2, 0, 0, i%10); }
        for (int i = 0; i < 18; ++i) addJob (g, gd, "02_Drum_OneShots", "Claps", "GP_HSE_CLP_" + pad2(i+1) + ".wav", 0, "-", 3, 0, 0, i%10);
        for (int i = 0; i < 14; ++i) addJob (g, gd, "02_Drum_OneShots", "Snares", "GP_HSE_SNR_" + pad2(i+1) + ".wav", 0, "-", 4, 0, 0, i%10);
        for (int i = 0; i < 16; ++i) addJob (g, gd, "02_Drum_OneShots", "Closed_Hats", "GP_HSE_CHH_" + pad2(i+1) + ".wav", 0, "-", 5, 0, 0, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "02_Drum_OneShots", "Open_Hats", "GP_HSE_OHH_" + pad2(i+1) + ".wav", 0, "-", 6, 0, 0, i%10);
        for (int i = 0; i < 18; ++i) addJob (g, gd, "02_Drum_OneShots", "Percs_&_Shakers", "GP_HSE_PER_" + pad2(i+1) + ".wav", 0, "-", 7, i%3, 0, i%10);

        for (int i = 0; i < 20; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Bass_Loops", "GP_HSE_BA_" + std::string(kHouseBassNames[i%6]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm_" + k.name + ".wav", bpms[i%3], k.name, 8, 0, 2, i%10); }
        for (int i = 0; i < 16; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Chord_Loops", "GP_HSE_CH_" + std::string(kHouseChordNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm_" + k.name + ".wav", bpms[i%3], k.name, 8, 1, 2, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Arp_Loops", "GP_HSE_ARP_" + std::string(kHouseArpNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm_" + k.name + ".wav", bpms[i%3], k.name, 8, 2, 2, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Synth_&_Lead_Loops", "GP_HSE_LD_" + std::string(kHouseLeadNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm_" + k.name + ".wav", bpms[i%3], k.name, 8, 3, 2, i%10); }

        for (int i = 0; i < 18; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Bass_Shots", "GP_HSE_BA_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 0, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Pluck_Shots", "GP_HSE_PL_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 1, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Chord_Stabs", "GP_HSE_CH_Stab_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 2, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Leads_&_EarCandy", "GP_HSE_EC_Lead_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 3, 0, i%10); }

        for (int i = 0; i < 12; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "05_FX_&_Atmospheres", "Atmospheres", "GP_HSE_ATM_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm_" + k.name + ".wav", bpms[i%3], k.name, 10, 0, 4, i%10); }
        for (int i = 0; i < 10; ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Uplifters", "GP_HSE_UPL_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm.wav", bpms[i%3], "-", 10, 1, 2, i%10);
        for (int i = 0; i < 8;  ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Downlifters", "GP_HSE_DWN_" + pad2(i+1) + "_" + std::to_string(bpms[i%3]) + "bpm.wav", bpms[i%3], "-", 10, 2, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Impacts_&_Sweeps", "GP_HSE_IMP_" + pad2(i+1) + ".wav", 0, "-", 10, 3, 0, i%10);
    }

    // ==================== 2. TECHNO (333) ====================
    {
        const auto g = sf::Genre::Techno; const char* gd = "02_TECHNO";
        const int bpms[4] = { 130, 132, 134, 136 };
        for (int i = 0; i < 18; ++i) addJob (g, gd, "01_Drum_Loops", "Full_Drum_Loops", "GP_TCH_DRL_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 0, 2, i%10);
        for (int i = 0; i < 16; ++i) { const auto& k = sf::kClubKeys[i%10]; std::string kn = sf::noteNameOnly(k.rootMidi); addJob (g, gd, "01_Drum_Loops", "Rumble_Kick_Loops", "GP_TCH_RUM_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + kn + ".wav", bpms[i%4], kn, 1, 0, 2, i%10); }
        for (int i = 0; i < 14; ++i) addJob (g, gd, "01_Drum_Loops", "Top_&_Ride_Loops", "GP_TCH_TOP_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 1, 2, i%10);
        for (int i = 0; i < 12; ++i) addJob (g, gd, "01_Drum_Loops", "Industrial_Perc_Loops", "GP_TCH_IND_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 3, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "01_Drum_Loops", "Drum_Fills", "GP_TCH_FIL_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 4, 1, i%10);

        for (int i = 0; i < 26; ++i) { const auto& k = sf::kClubKeys[i%10]; std::string kn = sf::noteNameOnly(k.rootMidi); addJob (g, gd, "02_Drum_OneShots", "Kicks", "GP_TCH_KCK_" + pad2(i+1) + "_" + kn + ".wav", 0, kn, 2, 0, 0, i%10); }
        for (int i = 0; i < 16; ++i) addJob (g, gd, "02_Drum_OneShots", "Claps", "GP_TCH_CLP_" + pad2(i+1) + ".wav", 0, "-", 3, 0, 0, i%10);
        for (int i = 0; i < 14; ++i) addJob (g, gd, "02_Drum_OneShots", "Snares", "GP_TCH_SNR_" + pad2(i+1) + ".wav", 0, "-", 4, 0, 0, i%10);
        for (int i = 0; i < 16; ++i) addJob (g, gd, "02_Drum_OneShots", "Closed_Hats", "GP_TCH_CHH_" + pad2(i+1) + ".wav", 0, "-", 5, 0, 0, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "02_Drum_OneShots", "Open_Hats_&_Rides", "GP_TCH_RID_" + pad2(i+1) + ".wav", 0, "-", 6, i%2, 0, i%10);
        for (int i = 0; i < 18; ++i) addJob (g, gd, "02_Drum_OneShots", "Industrial_Percs", "GP_TCH_IND_" + pad2(i+1) + ".wav", 0, "-", 7, 1, 0, i%10);

        for (int i = 0; i < 20; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Bass_Loops", "GP_TCH_BA_" + std::string(kTechBassNames[i%6]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 0, 2, i%10); }
        for (int i = 0; i < 15; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Acid_303_&_Arp_Loops", "GP_TCH_ACID_" + std::string(kTechAcidNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 2, 2, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Dark_Stab_&_Chord_Loops", "GP_TCH_STAB_" + std::string(kTechStabNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 1, 2, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Synth_&_Lead_Loops", "GP_TCH_LD_" + std::string(kTechLeadNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 3, 2, i%10); }

        for (int i = 0; i < 18; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Bass_Shots", "GP_TCH_BA_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 0, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Rave_&_Warehouse_Stabs", "GP_TCH_STAB_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 2, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Hypnotic_Plucks", "GP_TCH_PL_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 1, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "EarCandy_&_Glitches", "GP_TCH_EC_Glitch_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 3, 0, i%10); }

        for (int i = 0; i < 12; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "05_FX_&_Atmospheres", "Atmospheres", "GP_TCH_ATM_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 10, 0, 4, i%10); }
        for (int i = 0; i < 10; ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Uplifters", "GP_TCH_UPL_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 10, 1, 2, i%10);
        for (int i = 0; i < 8;  ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Downlifters", "GP_TCH_DWN_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 10, 2, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Impacts", "GP_TCH_IMP_" + pad2(i+1) + ".wav", 0, "-", 10, 3, 0, i%10);
    }

    // ==================== 3. TRANCE (333) ====================
    {
        const auto g = sf::Genre::Trance; const char* gd = "03_TRANCE";
        const int bpms[4] = { 136, 138, 140, 142 };
        for (int i = 0; i < 20; ++i) addJob (g, gd, "01_Drum_Loops", "Full_Drum_Loops", "GP_TRN_DRL_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 0, 2, i%10);
        for (int i = 0; i < 16; ++i) addJob (g, gd, "01_Drum_Loops", "Offbeat_909_Hat_Loops", "GP_TRN_HAT_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 2, 2, i%10);
        for (int i = 0; i < 14; ++i) addJob (g, gd, "01_Drum_Loops", "Top_Loops", "GP_TRN_TOP_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 1, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "01_Drum_Loops", "Perc_&_Shaker_Loops", "GP_TRN_PRC_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 3, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "01_Drum_Loops", "Buildup_Snare_Fills", "GP_TRN_FIL_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 0, 4, 1, i%10);

        for (int i = 0; i < 24; ++i) { const auto& k = sf::kClubKeys[i%10]; std::string kn = sf::noteNameOnly(k.rootMidi); addJob (g, gd, "02_Drum_OneShots", "Kicks", "GP_TRN_KCK_" + pad2(i+1) + "_" + kn + ".wav", 0, kn, 2, 0, 0, i%10); }
        for (int i = 0; i < 18; ++i) addJob (g, gd, "02_Drum_OneShots", "Claps", "GP_TRN_CLP_" + pad2(i+1) + ".wav", 0, "-", 3, 0, 0, i%10);
        for (int i = 0; i < 14; ++i) addJob (g, gd, "02_Drum_OneShots", "Snares", "GP_TRN_SNR_" + pad2(i+1) + ".wav", 0, "-", 4, 0, 0, i%10);
        for (int i = 0; i < 16; ++i) addJob (g, gd, "02_Drum_OneShots", "Closed_Hats", "GP_TRN_CHH_" + pad2(i+1) + ".wav", 0, "-", 5, 0, 0, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "02_Drum_OneShots", "Open_Hats_&_Rides", "GP_TRN_OHH_" + pad2(i+1) + ".wav", 0, "-", 6, i%2, 0, i%10);
        for (int i = 0; i < 18; ++i) addJob (g, gd, "02_Drum_OneShots", "Percs_&_Crashes", "GP_TRN_CRH_" + pad2(i+1) + ".wav", 0, "-", 7, (i%3==0 ? 3 : 0), 0, i%10);

        for (int i = 0; i < 20; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Bass_Loops", "GP_TRN_BA_" + std::string(kTranceBassNames[i%6]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 0, 2, i%10); }
        for (int i = 0; i < 16; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Euphoric_Arp_Loops", "GP_TRN_ARP_" + std::string(kTranceArpNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 2, 2, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Supersaw_Chord_Loops", "GP_TRN_CH_" + std::string(kTranceChordNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 1, 2, i%10); }
        for (int i = 0; i < 13; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "03_Melodic_&_Bass_Loops", "Lead_&_Pluck_Loops", "GP_TRN_LD_" + std::string(kTranceLeadNames[i%4]) + "_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 8, 3, 2, i%10); }

        for (int i = 0; i < 18; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Bass_Shots", "GP_TRN_BA_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 0, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Supersaw_&_Lead_Shots", "GP_TRN_LD_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 3, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Pluck_&_Bell_Shots", "GP_TRN_PL_Shot_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 1, 0, i%10); }
        for (int i = 0; i < 14; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "04_Synth_OneShots", "Rave_Chords_&_EarCandy", "GP_TRN_CH_Rave_" + pad2(i+1) + "_" + k.name + ".wav", 0, k.name, 9, 2, 0, i%10); }

        for (int i = 0; i < 12; ++i) { const auto& k = sf::kClubKeys[i%10]; addJob (g, gd, "05_FX_&_Atmospheres", "Atmospheres", "GP_TRN_ATM_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm_" + k.name + ".wav", bpms[i%4], k.name, 10, 0, 4, i%10); }
        for (int i = 0; i < 10; ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Uplifters", "GP_TRN_UPL_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 10, 1, 2, i%10);
        for (int i = 0; i < 8;  ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Downlifters", "GP_TRN_DWN_" + pad2(i+1) + "_" + std::to_string(bpms[i%4]) + "bpm.wav", bpms[i%4], "-", 10, 2, 2, i%10);
        for (int i = 0; i < 10; ++i) addJob (g, gd, "05_FX_&_Atmospheres", "Impacts_&_Reverse", "GP_TRN_IMP_" + pad2(i+1) + ".wav", 0, "-", 10, 3, 0, i%10);
    }

    return jobs;
}

static sf::MasterStats executeJob (const fs::path& outRoot, const SampleJob& j)
{
    sf::Rng rng (j.seed);
    sf::StereoBuffer buf;
    bool isOneShot = false;
    const auto& key = sf::kClubKeys[static_cast<size_t> (j.keyIdx % sf::kClubKeys.size())];

    switch (j.kind)
    {
        case 0: // Drum loop / fill
            buf = sf::renderDrumLoop (j.genre, j.subType, rng, j.bpm, j.bars, key.rootMidi);
            isOneShot = (j.subType == 4);
            break;
        case 1: // Techno Rumble kick loop
            buf = sf::renderRumbleKickLoop (rng, j.bpm, j.bars, key.rootMidi);
            break;
        case 2: // Kick one-shot
        {
            isOneShot = true;
            const float tail = (j.genre == sf::Genre::House) ? rng.range (0.34f, 0.56f)
                             : (j.genre == sf::Genre::Techno) ? rng.range (0.42f, 0.68f)
                                                              : rng.range (0.28f, 0.42f);
            buf.resize (static_cast<size_t> (tail * sf::kSampleRateF));
            const float bodyHz = sf::midiToHz (static_cast<float> (key.rootMidi - 12));
            sf::renderKick (buf, 0, rng, bodyHz,
                            rng.range (2.8f, 4.4f),
                            rng.range (0.025f, 0.055f),
                            rng.range (0.14f, 0.28f),
                            j.genre == sf::Genre::Trance ? rng.range (0.7f, 1.0f) : rng.range (0.4f, 0.85f),
                            j.genre == sf::Genre::Techno ? rng.range (0.35f, 0.78f) : rng.range (0.12f, 0.42f),
                            1.0f, tail);
            break;
        }
        case 3: // Clap one-shot
            isOneShot = true;
            buf.resize (static_cast<size_t> (0.42f * sf::kSampleRateF));
            sf::renderClap (buf, 0, rng, rng.range (950.0f, 2200.0f), rng.range (0.09f, 0.19f), rng.range (0.55f, 0.95f),
                            j.genre == sf::Genre::Techno ? rng.range (0.25f, 0.65f) : rng.range (0.08f, 0.30f), 0.95f);
            break;
        case 4: // Snare one-shot
            isOneShot = true;
            buf.resize (static_cast<size_t> (0.40f * sf::kSampleRateF));
            sf::renderSnare (buf, 0, rng, rng.range (160.0f, 285.0f), rng.range (0.08f, 0.17f),
                             rng.range (0.65f, 1.0f), rng.range (0.12f, 0.48f), 0.95f);
            break;
        case 5: // Closed hat one-shot
            isOneShot = true;
            buf.resize (static_cast<size_t> (0.18f * sf::kSampleRateF));
            sf::renderHat (buf, 0, rng, rng.range (0.024f, 0.058f), rng.range (0.85f, 1.25f), 0.0f, false, 0.85f);
            break;
        case 6: // Open hat / ride one-shot
            isOneShot = true;
            buf.resize (static_cast<size_t> (0.72f * sf::kSampleRateF));
            sf::renderHat (buf, 0, rng, rng.range (0.16f, 0.32f), rng.range (0.82f, 1.22f), 0.0f, (j.subType == 1), 0.85f);
            break;
        case 7: // Perc / shaker / crash
            isOneShot = true;
            buf.resize (static_cast<size_t> ((j.subType == 3 ? 1.85f : 0.48f) * sf::kSampleRateF));
            sf::renderPerc (buf, 0, rng, j.subType, sf::midiToHz (static_cast<float> (key.rootMidi + rng.rangeInt (0, 18))),
                            j.subType == 3 ? rng.range (0.65f, 1.1f) : rng.range (0.07f, 0.22f), rng.bipolar() * 0.25f, 0.9f);
            break;
        case 8: // Melodic / bass 2-bar loop
            buf = sf::renderMelodicLoop (j.genre, j.subType, rng, j.bpm, j.keyIdx);
            break;
        case 9: // Synth one-shot
            isOneShot = true;
            buf = sf::renderSynthOneShot (j.genre, j.subType, rng, j.keyIdx);
            break;
        case 10: // FX & Atmosphere
            buf = sf::renderFxSample (j.genre, j.subType, rng, j.bpm > 0 ? j.bpm : 126, j.keyIdx);
            isOneShot = (j.subType != 0);
            break;
    }

    const fs::path target = outRoot / j.genreDir / j.categoryDir / j.subDir / j.filename;
    const float peakTarget = (j.kind == 2 || j.kind == 1) ? -0.6f : (j.kind == 10 && j.subType == 0 ? -3.0f : -0.8f);
    return sf::masterAndWriteWav (target, buf, isOneShot, peakTarget, true);
}

int main (int argc, char* argv[])
{
    const fs::path outRoot = (argc > 1) ? fs::path (argv[1]) : fs::path ("/home/antigravity/grid-pulse-samples");
    const auto t0 = std::chrono::steady_clock::now();

    auto jobs = buildJobList();
    if (jobs.size() != 1000)
    {
        std::cerr << "[ERROR] Expected 1000 jobs, got " << jobs.size() << std::endl;
        return 1;
    }

    std::vector<sf::MasterStats> results (jobs.size());
    std::atomic<size_t> nextIdx { 0 };
    std::atomic<size_t> failCount { 0 };
    const unsigned int nThreads = std::max (1u, std::min (8u, std::thread::hardware_concurrency()));

    std::cout << "Generating " << jobs.size() << " stereo 44.1kHz/16-bit WAV samples using "
              << nThreads << " threads -> " << outRoot << std::endl;

    std::vector<std::thread> workers;
    for (unsigned int t = 0; t < nThreads; ++t)
    {
        workers.emplace_back ([&]()
        {
            while (true)
            {
                const size_t idx = nextIdx.fetch_add (1, std::memory_order_relaxed);
                if (idx >= jobs.size()) break;
                auto st = executeJob (outRoot, jobs[idx]);
                if (! st.ok) failCount.fetch_add (1, std::memory_order_relaxed);
                results[idx] = st;
            }
        });
    }
    for (auto& w : workers) w.join();

    // Generate 30 bonus MIDI files
    generateAllMidi (outRoot / "04_MIDI_&_GUIDE" / "MIDI");

    // Write SAMPLE_CATALOG.csv
    fs::create_directories (outRoot / "04_MIDI_&_GUIDE");
    std::ofstream csv (outRoot / "04_MIDI_&_GUIDE" / "SAMPLE_CATALOG.csv");
    csv << "index,genre,category,subcategory,filename,bpm,key,duration_sec,rms_dbfs,peak_dbfs\n";
    for (size_t i = 0; i < jobs.size(); ++i)
    {
        const auto& j = jobs[i];
        const auto& s = results[i];
        csv << j.index << ","
            << j.genreDir << ","
            << j.categoryDir << ","
            << j.subDir << ","
            << j.filename << ","
            << j.bpm << ","
            << j.keyLabel << ","
            << std::fixed << std::setprecision (3) << s.durationSec << ","
            << std::setprecision (2) << s.rmsDb << ","
            << std::setprecision (2) << s.peakDb << "\n";
    }
    csv.close();

    const double elapsed = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    std::cout << "DONE: " << jobs.size() << " WAVs + 30 MIDIs + catalog written in "
              << std::fixed << std::setprecision (2) << elapsed << "s (failures=" << failCount.load() << ")" << std::endl;

    return failCount.load() == 0 ? 0 : 1;
}
