#pragma once
#include "driver/rmt_encoder.h"

#define RMT_RESOLUTION_HZ 16000000
#define FRAME_TICKS        7812
#define TICKS_PER_US       16

// RMT resolution: 16 MHz = 0.0625 us per tick
// Frame period: 488.25 us = 7812 ticks
// Protocol: 10 addr bits + 8 data bits, MSB first, with latch at end
// Clock idles LOW, Data idles HIGH

// Clock pattern: same for every frame
// 18 clock pulses: 9 normal (1us high), 1 long (6us high), 7 normal (1us high), 1 latch (4us high)
static const rmt_symbol_word_t clock_pattern[] = {
    { .duration0 =    16, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    96, .level1 = 1 },  // 6us high (addr/data boundary)
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    16, .level1 = 1 },
    { .duration0 =    32, .level0 = 0, .duration1 =    64, .level1 = 1 },  // 4us high (latch pulse)
    { .duration0 =  6836, .level0 = 0, .duration1 =     0, .level1 = 0 },  // idle low + end
    { .duration0 =     0, .level0 = 0, .duration1 =     0, .level1 = 0 },  // end marker
};

struct timing_event_t {
    float t;
    int level;
};

struct pulse_t {
    int ticks;
    int level;
};

// Build data channel RMT symbols for a given FD1642 addr + data byte
// Returns the number of symbols written (including end marker)
static int build_data_frame(rmt_symbol_word_t *out, uint8_t addr, uint8_t data_byte)
{
    // Compute all 18 bit values
    uint16_t phase1 = ((uint16_t)(addr & 0x0F)) << 6;
    int bits[18];
    for (int i = 0; i < 10; i++) {
        bits[i] = (phase1 >> (9 - i)) & 1;
    }
    for (int i = 0; i < 8; i++) {
        bits[10 + i] = (data_byte >> (7 - i)) & 1;
    }

    // Build timed data-line transitions
    // Timing per bit cycle:
    //   Normal:     1us data setup + 1us clk high + 1us clk low = 3us
    //   Bit 9:      1us data setup + 6us clk high + 1us clk low = 8us
    //   Bit 17:     1us data setup + 2us clk high + 1us dat low + 1us dat high + 1us clk low = 6us
    timing_event_t events[40];
    int num_events = 0;
    float t = 0.0f;

    for (int b = 0; b < 18; b++) {
        events[num_events++] = {t, bits[b]};
        t += 1.0f;  // data setup

        if (b == 9) {
            t += 6.0f;  // long clock high
        } else if (b == 17) {
            t += 2.0f;  // clock high before latch
            events[num_events++] = {t, 0};  // data LOW (latch)
            t += 1.0f;
            events[num_events++] = {t, 1};  // data HIGH
            t += 1.0f;
        } else {
            t += 1.0f;  // normal clock high
        }
        t += 1.0f;  // clock low hold
    }

    // Deduplicate consecutive same-level
    timing_event_t clean[40];
    int num_clean = 0;
    clean[num_clean++] = events[0];
    for (int i = 1; i < num_events; i++) {
        if (events[i].level != clean[num_clean - 1].level) {
            clean[num_clean++] = events[i];
        }
    }

    // Build pulses
    pulse_t pulses[40];
    int num_pulses = 0;
    for (int i = 0; i < num_clean - 1; i++) {
        int ticks = (int)((clean[i + 1].t - clean[i].t) * TICKS_PER_US + 0.5f);
        if (ticks > 0) {
            if (num_pulses > 0 && pulses[num_pulses - 1].level == clean[i].level) {
                pulses[num_pulses - 1].ticks += ticks;
            } else {
                pulses[num_pulses++] = {ticks, clean[i].level};
            }
        }
    }

    // Tail to fill frame
    float last_t = clean[num_clean - 1].t;
    int last_level = clean[num_clean - 1].level;
    int remaining = FRAME_TICKS - (int)(last_t * TICKS_PER_US + 0.5f);
    if (remaining > 0) {
        if (num_pulses > 0 && pulses[num_pulses - 1].level == last_level) {
            pulses[num_pulses - 1].ticks += remaining;
        } else {
            pulses[num_pulses++] = {remaining, last_level};
        }
    }

    // Pack into rmt_symbol_word_t
    int sym_idx = 0;
    int p = 0;
    while (p < num_pulses) {
        if (p + 1 < num_pulses) {
            out[sym_idx].duration0 = pulses[p].ticks;
            out[sym_idx].level0 = pulses[p].level;
            out[sym_idx].duration1 = pulses[p + 1].ticks;
            out[sym_idx].level1 = pulses[p + 1].level;
            p += 2;
        } else {
            out[sym_idx].duration0 = pulses[p].ticks;
            out[sym_idx].level0 = pulses[p].level;
            out[sym_idx].duration1 = 0;
            out[sym_idx].level1 = 0;
            p += 1;
        }
        sym_idx++;
    }

    // End marker
    out[sym_idx].duration0 = 0;
    out[sym_idx].level0 = 0;
    out[sym_idx].duration1 = 0;
    out[sym_idx].level1 = 0;
    sym_idx++;

    return sym_idx;
}
