T5 replay save feedback, metadata and read-only playback groundwork

The live recorder, immutable storage and GameMode::SaveCurrentReplay API are complete. F6 is bound only when no custom gameplay key uses F6 and executes while paused. SaveCurrentReplay emits consumable filename/failure status; Canvas shows a four-second Shipping-safe toast and clears stale text. Storage exposes validated bounded List/ListMetadata and non-destructive pending diagnostics.

Replay core now exposes PlayUntil: bounded prefix playback into a separate board state. It validates the recording and cursor before touching output, supports abortable browser previews later, and never mutates live GameMode/board/input. It is not wired to player UI or playback controls.

Validation: T5_playback_cursor_build.log compiled Editor; T5_playback_cursor_tests.log has50 project tests Success, exit0. Physical F6/window, replay browser/playback UI, visual/screenshot acceptance and UMG approval remain incomplete.
