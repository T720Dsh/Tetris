# Settings parsing safety

Base e43c818. Existing settings loader cast arbitrary integers to uint8 skin/theme enums before validation, risking palette out-of-bounds reads. Added strict pure parser: optional sign and digits only, whitespace trim, magnitude checked before multiplication, int32 overflow rejected. Valid timing values clamp0–1000ms; malformed uses DAS130/ARR30 defaults. Skin/theme/material indices validate before enum cast and fall back to0.

No user settings file was deleted, moved, reset or rewritten during validation. Existing text format remains. Record-file parsing and enum writes from other future systems are not fully audited by this change.

Tests cover whitespace, zero ARR, negative/oversize timing, malformed suffix, empty/sign-only strings, overflow, negative/out-of-range skin and last valid enum index. Final evidence Saved/Logs/T2_settings_final_build.log (Succeeded) and T2_settings_final_tests.log: 27 project tests Success, TEST COMPLETE EXIT CODE=0. Initial include-path error is preserved in T2_settings_build.log; final parser no longer depends on that header.

No visual or real settings UI acceptance claimed.
