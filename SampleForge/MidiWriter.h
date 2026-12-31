#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

namespace sf
{
struct MidiNoteEvent
{
    int startTick;
    int durationTicks;
    uint8_t note;
    uint8_t velocity;
};

inline void writeVarLen (std::vector<uint8_t>& out, uint32_t value)
{
    uint32_t buffer = value & 0x7F;
    while ((value >>= 7) > 0)
    {
        buffer <<= 8;
        buffer |= ((value & 0x7F) | 0x80);
    }
    while (true)
    {
        out.push_back (static_cast<uint8_t> (buffer & 0xFF));
        if (buffer & 0x80)
            buffer >>= 8;
        else
            break;
    }
}

inline void writeBE32 (std::vector<uint8_t>& out, uint32_t v)
{
    out.push_back (static_cast<uint8_t> ((v >> 24) & 0xFF));
    out.push_back (static_cast<uint8_t> ((v >> 16) & 0xFF));
    out.push_back (static_cast<uint8_t> ((v >> 8) & 0xFF));
    out.push_back (static_cast<uint8_t> (v & 0xFF));
}

inline void writeBE16 (std::vector<uint8_t>& out, uint16_t v)
{
    out.push_back (static_cast<uint8_t> ((v >> 8) & 0xFF));
    out.push_back (static_cast<uint8_t> (v & 0xFF));
}

inline bool writeMidiFile (const std::filesystem::path& path,
                           const std::vector<MidiNoteEvent>& notes,
                           int bpm,
                           int ppq = 480)
{
    struct RawEv
    {
        int tick;
        int order; // noteOff before noteOn at same tick
        std::vector<uint8_t> bytes;
    };

    std::vector<RawEv> events;
    // Tempo meta event at tick 0
    const uint32_t mpqn = static_cast<uint32_t> (60000000 / std::max (60, bpm));
    events.push_back ({ 0, 0, { 0xFF, 0x51, 0x03,
                                static_cast<uint8_t> ((mpqn >> 16) & 0xFF),
                                static_cast<uint8_t> ((mpqn >> 8) & 0xFF),
                                static_cast<uint8_t> (mpqn & 0xFF) } });

    for (const auto& n : notes)
    {
        events.push_back ({ n.startTick, 2, { 0x90, n.note, n.velocity } });
        events.push_back ({ n.startTick + std::max (10, n.durationTicks), 1, { 0x80, n.note, 0x00 } });
    }

    std::sort (events.begin(), events.end(), [] (const RawEv& a, const RawEv& b)
    {
        if (a.tick != b.tick) return a.tick < b.tick;
        return a.order < b.order;
    });

    std::vector<uint8_t> track;
    int lastTick = 0;
    for (const auto& ev : events)
    {
        const uint32_t delta = static_cast<uint32_t> (std::max (0, ev.tick - lastTick));
        writeVarLen (track, delta);
        track.insert (track.end(), ev.bytes.begin(), ev.bytes.end());
        lastTick = ev.tick;
    }
    // End of track
    writeVarLen (track, 0);
    track.push_back (0xFF);
    track.push_back (0x2F);
    track.push_back (0x00);

    std::vector<uint8_t> file;
    file.insert (file.end(), { 'M', 'T', 'h', 'd' });
    writeBE32 (file, 6);
    writeBE16 (file, 0); // Type 0
    writeBE16 (file, 1); // 1 track
    writeBE16 (file, static_cast<uint16_t> (ppq));

    file.insert (file.end(), { 'M', 'T', 'r', 'k' });
    writeBE32 (file, static_cast<uint32_t> (track.size()));
    file.insert (file.end(), track.begin(), track.end());

    std::filesystem::create_directories (path.parent_path());
    std::ofstream out (path, std::ios::binary);
    if (! out) return false;
    out.write (reinterpret_cast<const char*> (file.data()), static_cast<std::streamsize> (file.size()));
    return out.good();
}

} // namespace sf
