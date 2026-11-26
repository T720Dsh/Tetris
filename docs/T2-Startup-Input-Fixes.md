# Startup/input static defects

Base: 9bc830d. Static review found HUD Tick resolving GameMode also forced State=Menu, which could cancel a started game or -AutoPlay state. Removed that write: GameMode remains state owner.

BoardActor mouse drag read GetInputMouseDelta into DX/DY, then applied a second rotation using uninitialized FVector2D MouseDelta. Removed the second/uninitialized path; valid delta is applied once.

Evidence: Saved/Logs/T2_startup_input_build.log succeeded; Saved/Logs/T2_startup_input_tests.log has 24 project tests Success, TEST COMPLETE EXIT CODE=0. These core tests are regression coverage, not dedicated world/UI/physical mouse verification. Actual AutoPlay/drag UI test still needed. No new visual acceptance claimed.

Previously cooked Shipping archive a9fb60f does not contain these changes; must rebuild a fresh archive before claiming packaged fixes.
