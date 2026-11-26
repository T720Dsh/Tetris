# Immutable replay storage (not yet connected to live recording)

SaveNew encodes before filesystem changes, writes a unique GUID.tpr.pending under ProjectSavedDir/Replays, flushes/closes, then publishes with no-replace same-directory Move. Existing recordings/settings/records are not replaced or deleted; failed pending writes remain for diagnosis. This reduces partial-publication risk but no crash/power-loss fault injection was run, so full crash-durability is not proven.

Load accepts only 32 hex digits plus .tpr, opens only that name under Replays, checks handle size before allocating (24–500024 bytes), then uses CRC/semantic decode. Failed load does not mutate the output recording. This is a local feature, not protection against a hostile process modifying the Saved directory.

T5_storage_build.log succeeded; T5_storage_tests.log has35 project tests Success and TEST COMPLETE EXIT CODE=0. Real filesystem round-trip created two unique34-byte synthetic files and verified original seed remained unchanged, second seed loads, successful publish leaves no pending name, invalid paths and recording versions reject. Files retained under Saved/Replays, ignored bygit; existing files untouched. Engine startup Condition failed noise precedes project testing and is not claimed absent.

Missing: live input recorder integration, replay list/playback controls, mode result-state capture, migration and graceful-exit acceptance. Do not call T5 complete.
