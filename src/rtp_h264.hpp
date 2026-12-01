#pragma once

#include "h264_nal.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace p4_stream {

struct RtpPacket {
    uint32_t timestamp = 0;
    uint16_t sequence = 0;
    bool marker = false;
    std::vector<uint8_t> bytes;
};

class RtpH264Packetizer {
public:
    explicit RtpH264Packetizer(uint32_t ssrc = 0x50344832, size_t max_payload_bytes = 1200)
        : ssrc_(ssrc), max_payload_(max_payload_bytes > 16 ? max_payload_bytes : 1200) {}

    void packetize_nal(const NalUnit& nal, uint32_t rtp_timestamp, bool marker_bit,
                       std::vector<RtpPacket>& out_packets) {
        if (!nal.payload || nal.payload_size == 0) {
            return;
        }

        // Single NAL Unit packet (RFC 6184 Section 5.6)
        if (nal.payload_size <= max_payload_) {
            RtpPacket pkt = make_header(rtp_timestamp, marker_bit);
            pkt.bytes.insert(pkt.bytes.end(), nal.payload, nal.payload + nal.payload_size);
            out_packets.push_back(pkt);
            return;
        }

        // Fragmentation Unit FU-A (RFC 6184 Section 5.8)
        uint8_t nal_header = nal.payload[0];
        uint8_t f_bit = nal_header & 0x80;
        uint8_t nri_bits = nal_header & 0x60;
        uint8_t nal_type = nal_header & 0x1F;
        uint8_t fu_indicator = static_cast<uint8_t>(f_bit | nri_bits | 28);  // FU-A = 28

        size_t offset = 1;  // skip original NAL header byte
        const size_t chunk_cap = max_payload_ - 2;

        while (offset < nal.payload_size) {
            size_t rem = nal.payload_size - offset;
            size_t chunk = rem > chunk_cap ? chunk_cap : rem;
            bool is_first = (offset == 1);
            bool is_last = (offset + chunk >= nal.payload_size);

            uint8_t fu_header = nal_type;
            if (is_first) {
                fu_header |= 0x80;  // S bit
            }
            if (is_last) {
                fu_header |= 0x40;  // E bit
            }

            RtpPacket pkt = make_header(rtp_timestamp, is_last ? marker_bit : false);
            pkt.bytes.push_back(fu_indicator);
            pkt.bytes.push_back(fu_header);
            pkt.bytes.insert(pkt.bytes.end(), nal.payload + offset, nal.payload + offset + chunk);
            out_packets.push_back(pkt);

            offset += chunk;
        }
    }

private:
    uint32_t ssrc_;
    size_t max_payload_;
    uint16_t seq_ = 0;

    RtpPacket make_header(uint32_t timestamp, bool marker) {
        RtpPacket pkt;
        pkt.timestamp = timestamp;
        pkt.sequence = seq_++;
        pkt.marker = marker;
        pkt.bytes.reserve(12 + max_payload_);

        // Standard 12-byte RTP header (V=2, P=0, X=0, CC=0, PT=96 dynamic)
        pkt.bytes.push_back(0x80);
        pkt.bytes.push_back(static_cast<uint8_t>((marker ? 0x80 : 0x00) | 96));
        pkt.bytes.push_back(static_cast<uint8_t>((pkt.sequence >> 8) & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>(pkt.sequence & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>((timestamp >> 24) & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>((timestamp >> 16) & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>((timestamp >> 8) & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>(timestamp & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>((ssrc_ >> 24) & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>((ssrc_ >> 16) & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>((ssrc_ >> 8) & 0xFF));
        pkt.bytes.push_back(static_cast<uint8_t>(ssrc_ & 0xFF));
        return pkt;
    }
};

}  // namespace p4_stream
