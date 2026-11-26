# T5 Deterministic board seed

Each FTetrisBoardState now carries InitialSeed and FRandomStream. NewGame(mode, seed) is an explicit deterministic overload; legacy NewGame(mode) chooses one seed from global RNG then uses only the board-local stream. Seven-bag shuffles and Cheese40 garbage use that stream, so visual/unrelated random calls cannot alter board sequence.

SeedIsolationAndCopy covers all seven modes, opening garbage/current/preview, 20 consumed bags, and copied-board stream state. RepeatedActionSequence compares same-seed rotations/moves/ticks/drops/locks and entire grids. Final T5_seed_build.log succeeded; T5_seed_tests.log has 31 project tests Success, TEST COMPLETE EXIT CODE=0.

This is deterministic-core groundwork, not a replay file format: no input recording, metadata, version migration or playback UI yet. No public product name change or release.
