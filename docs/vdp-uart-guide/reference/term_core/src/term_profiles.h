// The three profiles and the record they're stored as (terminal-setup "Three profiles", "Built-in
// profiles", "The stored record"; rev2-terminal-setup design D3). The board keeps the record's bytes;
// nothing here knows where.
#pragma once

#include <stdint.h>

#include "term_settings.h"

namespace term {

constexpr uint8_t kProfiles = 3;
enum ProfileId : uint8_t { kMac = 0, kSbc = 1, kA2 = 2 };

// The nine rates, slowest first ([UART] Table 8 p. 28; rev2-terminal "The host port").
constexpr uint8_t kRateCount = 9;
uint32_t rate_at(uint8_t i);
uint8_t rate_index(uint32_t baud);  // an unknown rate gives the fastest

const char* profile_name(uint8_t id);  // "MAC", "SBC" or "A2"
Settings builtin(uint8_t id);          // the profile's built-in values

struct Profiles {
    Settings set[kProfiles];
    uint8_t active;    // the profile the terminal runs
    uint8_t power_up;  // the one active after power-up
    bool unsaved;      // a power cycle would lose changes: Set-Up's title shows "*"

    void use_builtins();  // every profile built in, MAC active and at power-up
    Settings& current() { return set[active]; }
    const Settings& current() const { return set[active]; }
};

// The record, 102 bytes: "TS", the layout version, the power-up profile and the header's CRC, then each
// profile's settings packed in 30 bytes with its own CRC (design D3).
constexpr uint8_t kLayoutVersion = 1;
constexpr uint8_t kHeaderBytes = 6, kProfileBytes = 32;
constexpr uint8_t kRecordBytes = kHeaderBytes + kProfiles * kProfileBytes;

void store(const Profiles& p, uint8_t out[kRecordBytes]);

struct Loaded {
    bool blank;         // no record of ours: never saved, or another program's bytes
    bool other_layout;  // a record of ours, from another layout version
    uint8_t fell_back;  // bit n: profile n took its built-in values
};

// Loads a record. Whatever it can't supply comes from the built-ins: everything, with MAC active, if the
// header is bad or of another version; one profile, if only its CRC or its values are bad.
Loaded load(Profiles& p, const uint8_t in[kRecordBytes]);

}  // namespace term
