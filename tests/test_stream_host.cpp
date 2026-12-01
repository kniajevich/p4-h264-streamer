#include "h264_nal.hpp"
#include "rtp_h264.hpp"
#include <cassert>
#include <cstdio>
#include <vector>

int main() {
    using namespace p4_stream;

    // Minimal synthetic Annex-B stream: SPS + PPS + large IDR slice (forces FU-A)
    std::vector<uint8_t> annex_b;
    const uint8_t sc4[4] = {0x00, 0x00, 0x00, 0x01};
    const uint8_t sps[6] = {0x67, 0x42, 0xC0, 0x1F, 0xDA, 0x01};
    const uint8_t pps[4] = {0x68, 0xCE, 0x3C, 0x80};

    annex_b.insert(annex_b.end(), sc4, sc4 + 4);
    annex_b.insert(annex_b.end(), sps, sps + sizeof(sps));
    annex_b.insert(annex_b.end(), sc4, sc4 + 4);
    annex_b.insert(annex_b.end(), pps, pps + sizeof(pps));

    std::vector<uint8_t> idr(2600, 0x11);
    idr[0] = 0x65;  // IDR NAL unit type 5
    annex_b.insert(annex_b.end(), sc4, sc4 + 4);
    annex_b.insert(annex_b.end(), idr.begin(), idr.end());

    auto nals = parse_annex_b(annex_b.data(), annex_b.size());
    assert(nals.size() == 3);
    assert(nals[0].type == NalType::Sps);
    assert(nals[1].type == NalType::Pps);
    assert(nals[2].type == NalType::IdrSlice);
    assert(nals[2].is_keyframe());

    RtpH264Packetizer pktizer(0x12345678, 1200);
    std::vector<RtpPacket> packets;
    const uint32_t ts = 3000;  // 90kHz / 30fps
    for (size_t i = 0; i < nals.size(); ++i) {
        pktizer.packetize_nal(nals[i], ts, i + 1 == nals.size(), packets);
    }
    assert(packets.size() >= 5);

    // Emit Annex-B stream to stdout so callers can pipe/inspect bytes if needed
    std::fwrite(annex_b.data(), 1, annex_b.size(), stdout);
    std::fprintf(stderr, "OK: parsed %zu NALs into %zu RTP packets\n", nals.size(), packets.size());
    return 0;
}
