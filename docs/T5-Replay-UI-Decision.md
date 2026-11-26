# T5 replay save feedback and pending UI decisions

The live recorder, immutable storage and explicit GameMode::SaveCurrentReplay API are complete. F6 is bound only when no custom gameplay key uses F6 and executes while paused. SaveCurrentReplay emits a consumable status with the saved filename or generic failure reason. Canvas HUD consumes it for a four-second Shipping-safe toast; stale toast text is cleared after expiry. Reused snapshots use the same filename status.

Validation: T5_canvas_status_shipping_build.log compiled Shipping; T5_status_lifecycle_build.log compiled Editor; T5_status_lifecycle_tests.log has48 project tests Success, exit0. The first status run failed on output-variable reuse and missing reused status; retained T5_save_status_tests.log. Lifecycle coverage now checks one-shot consumption, repeated save status and invalid-recording failure status.

A replay browser still needs safe file-name listing, size/date limits, corrupt-file handling without deletion, preview metadata and read-only playback with input disabled. Current Canvas HUD has no replay screen; do not add one-off buttons before UMG proposal approval. Physical F6/window interaction, replay browsing/playback UI and visual acceptance remain incomplete.
