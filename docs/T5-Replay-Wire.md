# Replay wire format v1 (core only)

TetrisReplayCodec implements a bounded little-endian representation: magic TPR1, version, mode, seed bits, command count, then action byte plus IEEE float time bits per command, ending CRC32. Exact size=24+5*count bytes, max500024. No raw struct dumps, platform padding or filesystem operations. CRC detects accidental corruption, not authenticity or trusted scores.

Decode validates length/count/version/mode/CRC before allocating commands, then shares semantic Validate with Play. Unknown actions, nonfinite/invalid time, trailing data and excessive totals reject without mutating output. Encode likewise leaves output unchanged on invalid input.

Tests: byte-stable round trip, negative seed and float bits, decoded playback grid/score, every truncation, every single-byte bit flip, trailing byte, and semantic-invalid command with corrected CRC. T5_codec_build.log succeeded; T5_codec_tests.log:34 project tests Success, TEST COMPLETE EXIT CODE=0.

This is not a player-facing replay feature: no atomic file IO, production recording, playback UI, mode result-state recording, simulation-version migration or cross-UE deterministic guarantee. No user files changed.
