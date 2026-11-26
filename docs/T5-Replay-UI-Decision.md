# T5 replay save feedback and pending UI decisions

The live recorder, immutable storage and explicit GameMode::SaveCurrentReplay API are complete. F6 is bound only when no custom gameplay key uses F6 and executes while paused. SaveCurrentReplay emits a consumable status with saved filename or generic failure reason. Canvas HUD consumes it for a four-second Shipping-safe toast; stale text is cleared. Reused snapshots use same filename status.

Storage exposes read-only bounded List/ListMetadata APIs. Metadata includes validated filename, encoded byte size, mode, total command seconds and command count; list is sorted/capped at128 and every file is decoded/validated. CountPending reports stale `.tpr.pending` diagnostics bounded at128 without deleting, renaming or mutating files. This is browser/diagnostics groundwork only.

Validation: T5_replay_pending_build.log compiled Editor; T5_replay_pending_tests.log has49 project tests Success, exit0. Physical F6/window interaction, replay browsing/playback UI, visual and screenshot acceptance remain incomplete; UMG proposal approval is still required before a replay screen.
