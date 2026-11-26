# T2 startup/input fixes

Static audit found two concrete defects and fixed them:

1. HUD reference resolution no longer writes GameMode State=Menu. GameMode remains sole state owner, preserving AutoPlay and match start state.
2. Mouse drag now applies the actual DX/DY returned by GetInputMouseDelta once; removed a second rotation using uninitialized MouseDelta.
3. Rebinding now queues a safe next-tick input-component rebuild, clears held state, and avoids mutating key bindings inside the input callback. Escape/cancel also persists and requests the rebuild.

Evidence: T2_rebind_build.log succeeded; T2_rebind_tests.log has 25 project tests Success and TEST COMPLETE EXIT CODE=0. This is logic/regression evidence, not physical mouse/keyboard/handheld play or visual acceptance.

Shipping packages built before this commit do not contain these fixes and must be rebuilt.
