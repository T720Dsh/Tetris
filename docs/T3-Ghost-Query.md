# Bounded read-only ghost query

Replaced HUD ghost rendering's unbounded `while (CanPlace) Y++` loop with `FTetrisCore::GhostPiece`. The helper is read-only, copies the active piece, advances at most BoardH steps, rejects game-over/invalid type/out-of-range active pieces, and leaves output unchanged on failure. HUD also bounds stored-cell and active-piece palette indexing to types1..7.

The first new test run exposed an invalid fixture: two rotations placed the active piece above the legal spawn area, so rejection was correct; failure log T3_ghost_tests.log retained. Fixture was corrected to a legal Y and final T3_ghost_fixed_build.log succeeded; T3_ghost_fixed_tests.log has47 project tests Success, exit0. New tests cover all7 types×4 rotations, hard-drop agreement, read-only grid/random/spin state preservation, grounded result and invalid input refusal.

This is a safety/consistency gate, not a visual screenshot or performance proof.
