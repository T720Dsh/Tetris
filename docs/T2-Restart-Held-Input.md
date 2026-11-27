# Restart clears held input immediately

Normal R restart is Playing -> Playing, so the existing BoardActor Tick condition (clear only outside Playing/on focus loss) did not reset previous DAS/ARR or soft-drop state. StartGame now calls the actual BoardActor ClearHeldInput immediately before requesting rendering. New world test creates production GameMode/BoardActor, holds both directions, charges repeat, holds soft drop, then calls RestartGame and verifies reset plus fresh press availability.

T2_restart_input_build.log succeeded; T2_restart_input_tests.log:51 Success, exit0. No user settings/records changed by the fixture.

Read-only playability review also identified menu keyboard routing and final-line-clear versus subsequent spawn failure as separate high-impact issues for follow-up; not fixed by this input patch.
