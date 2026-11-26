# T5 Production command recorder

GameMode now owns ExecuteSimulationCommand: it records every resolved attempt (including blocked moves, failed rotations and rejected second Hold), then applies the same TetrisReplay::Apply command once. HardDrop distance is a presentation-only query before Apply; score/Lock occur exactly once in Apply. Tick records the original DeltaSeconds unchanged; no splitting. Recorder invalidates on any invalid/oversized command but live gameplay continues and no truncated recording can export. StartGame records the board seed. Actor movement/rotation/soft/hard/Hold dispatch through this path; original SFX, render and UpdateState paths remain.

T5_recorder_build.log succeeded. T5_recorder_tests.log has39 project tests Success, TEST COMPLETE EXIT CODE=0. Production GameMode world fixture compares every action against an independent Core reference, including blocked attempts, Hold rejection, large delta invalidation and paused dispatch.

No live disk auto-save or HUD/replay controls are connected. Explicit export to the existing immutable storage remains a future UI/product step. No user files were altered; no Release/push.
