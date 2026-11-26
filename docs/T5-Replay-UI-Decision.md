# T5 replay UI decision (pending product direction)

The live recorder, immutable storage and explicit GameMode::SaveCurrentReplay API are complete and tested. A player-facing save action should be deliberate, not an automatic write on pause/exit; it should show success path, failure reason and invalid-recording state without blocking gameplay. A replay browser needs safe file-name listing, size/date limits, corrupt-file handling (not deletion), preview metadata and a play button. Playback must use read-only simulation, disable live input and provide abort/return.

This stage adds a project-level F6 manual snapshot shortcut only when no custom gameplay binding already uses F6; it displays a non-blocking status message. It does not add a replay list or playback UI. T5_f6_build.log succeeded; T5_f6_tests.log:41 project tests Success, exit=0. No physical F6/window interaction test was run; replay save core is covered by existing production snapshot tests.

The current Canvas HUD has input/menu ownership complexity and no replay screen. Do not add a one-off button before deciding whether to approve the UMG migration proposal (docs/T4-UMG-Proposal.md). Required decisions: save shortcut/UI placement, visible replay count, playback mode/result behavior, corrupt/unsupported file handling.
