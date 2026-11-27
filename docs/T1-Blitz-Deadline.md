# Blitz120 exact simulation deadline

Core Tick previously processed the entire delta before GameMode checked120seconds, allowing gravity/lock/score events past the time limit and an overrun elapsed value. Tick now clamps each event step to remaining Blitz time, stops exactly120, discards overrun pending time and gives deadline precedence on gravity/lock ties. Resolved replay commands after expiry are no-ops, preventing delayed harddrop scoring. Endless remains unbounded by this cutoff.

New tests cover crossing1second delta from119.875, no post-deadline gravity, frozen clock/pending time, harddrop no-score/no-lock, tied lock deadline and Endless control. T1_blitz_deadline_build.log succeeded; T1_blitz_deadline_tests.log:54 Success, exit0. No human playthrough or cross-version replay compatibility claim; simulation semantics corrected for current build.
