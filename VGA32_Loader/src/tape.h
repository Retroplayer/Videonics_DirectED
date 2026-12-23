#pragma once
#include <stdint.h>
#include <string.h>

namespace tape {
constexpr unsigned samples = 224, lines = 525, headerRow = 17, dataRow = 71;
constexpr unsigned dataRows = 172, leadFields = 674;
constexpr uint8_t blank = 1, white = 3, sync = 0;

inline uint16_t crc(const uint8_t *data, unsigned length) {
    uint16_t value = 0;
    while (length--) {
        value ^= uint16_t(*data++) << 8;
        for (int i = 0; i < 8; ++i)
            value = (value << 1) ^ ((value & 0x8000) ? 0x8005 : 0);
    }
    return value;
}

inline void finish(uint8_t *record, unsigned length) {
    uint16_t sum = crc(record, length);
    record[length] = sum >> 8;
    record[length + 1] = sum;
}

inline unsigned blockFor(uint32_t field, unsigned blocks) {
    return (1 + (field - leadFields) / 2) % blocks;
}

inline void header(uint8_t *out, uint32_t field, unsigned blocks) {
    // Sequence discontinuity and leader modes from the 1.19 capture.
    uint16_t seq = field < 669 ? 0x214 + field : 0x259 + field - 669;
    uint8_t slot = uint8_t(seq) % 7;
    out[0] = 0x80;
    out[1] = seq >> 8;
    out[2] = seq;
    out[3] = 0;
    out[4] = field < 669 ? 0x4c : 0x48;
    out[5] = (slot == 0 || slot == 6);
    if (field >= leadFields) {
        unsigned block = blockFor(field, blocks);
        out[3] = block;
        out[4] = 0xc0 | ((block >> 8) & 1) | ((block >> 5) & 0x10)
                      | (block == blocks - 1 ? 2 : 0);
    }
    finish(out, 6);
    out[8] = 0;
}

// ESP32 I2S1 LCD 8-bit FIFO emits the upper halfword of each word first.
inline void paint(uint8_t *line, unsigned first, unsigned end, uint8_t level) {
    for (unsigned x = first; x < end; ++x) line[x ^ 2] = level;
}

// One 525-line frame. The second vertical interval starts 262.5 lines
// after the first. Horizontal sync stays on the continuous line grid.
inline void baseLine(uint8_t *line, unsigned row) {
    memset(line, blank, samples);
    for (unsigned half = 0; half < 2; ++half) {
        unsigned phase = (2 * row + half + 1) % 525;
        unsigned width = 0;
        if (phase < 18) width = (phase >= 6 && phase < 12) ? 96 : 8;
        else if (half == 0) width = 17;
        paint(line, half * samples/2, half * samples/2 + width, sync);
    }
}

inline void dataLine(uint8_t *line, const uint8_t *three) {
    baseLine(line, 30);
    for (unsigned bit = 0; bit < 24; ++bit) {
        // TBC x=134+32*i; sync edge near x=4; 910 samples per line.
        unsigned left = ((130 + bit * 32) * samples + 455) / 910;
        unsigned right = ((162 + bit * 32) * samples + 455) / 910;
        if (three[bit / 8] & (0x80 >> (bit % 8))) paint(line, left, right, white);
    }
}
}
