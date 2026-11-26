# T5 replay save feedback and pending UI decisions

The live recorder, immutable storage and explicit GameMode::SaveCurrentReplay API are complete. F6 is bound only when no custom gameplay key uses F6 and executes while paused. SaveCurrentReplay emits a consumable status with the saved filename or generic failure reason. Canvas HUD consumes it for a four-second Shipping-safe toast; stale toast text is cleared. Reused snapshots use the same filename status.

Added a read-only bounded storage List API: sorted GUID.tpr filenames only, max128 entries, each candidate decoded/validated before exposure; it never mutates files and rejects no-path traversal by delegating to the existing loader. This is storage groundwork, not a replay browser or playback UI.

Validation: T5_replay_list_build.log compiled Editor; T5_replay_list_tests.log has49 project tests Success, exit0. Existing status first-failure log remains retained. Current Canvas HUD has no replay screen; do not add one-off buttons before UMG proposal approval. Physical F6/window interaction, replay browsing/playback UI, visual and screenshot acceptance remain incomplete.
