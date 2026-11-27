# Replay metadata integration verification

Fixed the unfinished integration test without deleting historical recordings. A bounded alphabetical list does not guarantee that a newly generated random GUID is visible. The test now verifies the actual returned entries instead: sorted filenames, capacity, successful load, mode, command count, accumulated duration and exact on-disk size. Two newly saved recordings still independently verify immutable storage roundtrip.

Previous T5_replay_metadata_roundtrip_tests.log and fixed_tests.log remain failure evidence; the latter ran a stale binary because source changes had not been rebuilt. This checkpoint explicitly rebuilt TetrisReplayStorageTests.cpp before execution. T5_metadata_verified_build.log succeeded; T5_metadata_verified_tests.log:50 Success, TEST COMPLETE EXIT CODE0. No production logic changed, no existing recordings deleted. No UI or visual acceptance implied.
