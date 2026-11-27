# Production soft-drop frame-rate consistency

Soft drop previously advanced once per actor tick after a 50ms threshold, discarding leftover time and under-stepping at low frame rates. Production BoardActor now accumulates DeltaSeconds, processes up to16 50ms soft-drop steps per tick, preserves bounded remainder and stops on failed/terminal commands. Restart/focus cleanup remains intact.

Initial T2_softdrop_tests.log failed because its synthetic BoardActor was not bound to the GameMode, so production ExecuteSimulationCommand correctly returned false; failure log retained. Test fixture was corrected to bind the real GameMode, then T2_softdrop_fixed_build.log succeeded and T2_softdrop_fixed_tests.log recorded55 Success/exit0. No user records changed.

This validates the production Tick path at33.3ms frames and bounded timer, not human physical keyboard or visual acceptance.
