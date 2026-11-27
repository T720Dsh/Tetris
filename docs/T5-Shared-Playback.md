# Shared replay playback path

Play now delegates to PlayUntil with the full command count, eliminating duplicate simulation loops. The shared path validates version/mode/command semantics once, supports zero-count seeded snapshots, and preserves output on invalid cursor/recording. Expanded tests run all seven modes and compare full Play with full-count prefix playback, grid/score/random state, plus zero-command initial state.

T5_shared_play_build.log succeeded; T5_shared_play_tests.log has50 project tests Success, exit0. No UI, playback input, or live-board mutation was added.
