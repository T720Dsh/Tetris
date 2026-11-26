# Explicit replay snapshot save API

GameMode SaveCurrentReplay now connects live recorder export to immutable storage. It rejects not-started/empty/invalid recordings without changing output, and reuses the existing saved path for an unchanged command count within the current session. StartGame resets snapshot cache. Changed snapshots create new GUID files instead of overwriting. No automatic save or player input binding/UI was added in this stage.

Production world test verifies paused saving preserves live grid/time/random state, saved commands reload, repeated unchanged saves return same path, changed snapshots get distinct files, invalid recorder cannot export cached stale data, and a new session cannot reuse old cache. Synthetic test files remain under ignored Saved/Replays; existing files untouched.

T5_snapshot_build.log succeeded. T5_snapshot_tests.log:41 project tests Success, TEST COMPLETE EXIT CODE=0. This does not validate a physical key/button save flow, filesystem failure recovery, deleted cached-file handling or replay browsing/playback UI.
