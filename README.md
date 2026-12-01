# p4-h264-streamer

Low-latency hardware H.264 video encoder and network streamer scaffold for **ESP32-P4**.

## Architecture Overview

* **Target Hardware:** ESP32-P4 (dual-core RISC-V @ 400 MHz, hardware H.264 1080p encoder via `esp_h264`, 32 MB PSRAM ring buffering).
* **NAL Parser & Framer (`src/h264_nal.hpp`):** Splits Annex-B (`00 00 01` / `00 00 00 01`) bitstreams into individual NAL units (SPS, PPS, IDR, P-frames) and strips start codes.
* **RTP H.264 Packetizer (`src/rtp_h264.hpp`):** Packetizes NAL units into RFC 6184 Single NAL Unit or FU-A fragmented packets within MTU limits with 90 kHz RTP timestamps.
* **Host Validation Test (`tests/test_stream_host.cpp`):** Generates synthetic Annex-B + RTP packets on a desktop host so stream framing and SDP/RTP output can be verified before hardware bring-up.

## Quick Host Test (Linux / WSL2)

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Isrc tests/test_stream_host.cpp -o build/test_stream_host
./build/test_stream_host > /tmp/test_out.h264
ffprobe -show_frames /tmp/test_out.h264
```

## Status

* Host framing/packetizer scaffold and CI workflow ready; hardware `esp_h264` DMA/camera/HDMI capture integration pending target P4 board arrival.
