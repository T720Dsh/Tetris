# T5 replay UI decision and save feedback

The live recorder, immutable storage and explicit GameMode::SaveCurrentReplay API are complete. F6 is bound only when no custom gameplay key uses F6 and executes while paused. SaveCurrentReplay now emits a consumable status string with the saved filename or a generic failure reason; BoardActor passes that text to the on-screen feedback path, avoiding a DebugMessage-only implementation that may not be visible in Shipping. Reused snapshots produce the same status format.

T5_save_status_build.log succeeded; T5_save_status_fixed_tests.log has47 project tests Success, exit0. The first status test run failed on test output-variable reuse and exposed missing status on reused snapshots; failure log T5_save_status_tests.log retained. Production and test fixes were then rerun successfully.

A replay browser needs safe file-name listing, size/date limits, corrupt-file handling without deletion, preview metadata and read-only playback with input disabled. Current Canvas HUD has no replay screen; do not add one-off buttons before UMG proposal approval. Physical F6/window interaction, replay browsing/playback UI and visual acceptance remain incomplete.
