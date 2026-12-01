#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace p4_stream {

enum class NalType : uint8_t {
    Unspecified = 0,
    NonIdrSlice = 1,
    DataPartitionA = 2,
    DataPartitionB = 3,
    DataPartitionC = 4,
    IdrSlice = 5,
    Sei = 6,
    Sps = 7,
    Pps = 8,
    Aud = 9,
    EndOfSeq = 10,
    EndOfStream = 11,
    FillerData = 12
};

struct NalUnit {
    NalType type = NalType::Unspecified;
    uint8_t nri = 0;
    const uint8_t* payload = nullptr;
    size_t payload_size = 0;
    bool is_keyframe() const {
        return type == NalType::IdrSlice || type == NalType::Sps || type == NalType::Pps;
    }
};

// Finds Annex-B start code length (3 or 4 bytes) at offset, or 0 if not found.
inline size_t match_start_code(const uint8_t* data, size_t len, size_t pos) {
    if (pos + 3 <= len && data[pos] == 0x00 && data[pos + 1] == 0x00 && data[pos + 2] == 0x01) {
        return 3;
    }
    if (pos + 4 <= len && data[pos] == 0x00 && data[pos + 1] == 0x00 &&
        data[pos + 2] == 0x00 && data[pos + 3] == 0x01) {
        return 4;
    }
    return 0;
}

// Splits an Annex-B buffer into NAL units without heap copies.
inline std::vector<NalUnit> parse_annex_b(const uint8_t* data, size_t len) {
    std::vector<NalUnit> out;
    if (!data || len == 0) {
        return out;
    }

    size_t pos = 0;
    while (pos + 3 <= len) {
        size_t sc = match_start_code(data, len, pos);
        if (sc == 0) {
            ++pos;
            continue;
        }

        size_t nal_start = pos + sc;
        if (nal_start >= len) {
            break;
        }

        size_t nal_end = len;
        for (size_t i = nal_start; i + 3 <= len; ++i) {
            if (match_start_code(data, len, i) > 0) {
                nal_end = i;
                break;
            }
        }

        if (nal_end > nal_start) {
            uint8_t header = data[nal_start];
            NalUnit unit;
            unit.nri = static_cast<uint8_t>((header >> 5) & 0x03);
            unit.type = static_cast<NalType>(header & 0x1F);
            unit.payload = data + nal_start;
            unit.payload_size = nal_end - nal_start;
            out.push_back(unit);
        }

        pos = nal_end;
    }

    return out;
}

}  // namespace p4_stream
