# Production main-menu keyboard routing

The HUD advertised number keys1-7 and Enter, but Tick only called HandleRebindKeys; outside settings no menu key reached HandleKey. Added PollMenuKeys in normal HUD Tick, with settings capture exclusive. Number keys select/start the corresponding mode and Enter/Space starts SelectedModeIdx. Rebind mode does not fall through to menu shortcuts.

Production HUD world test verifies Three starts Sprint100, Enter starts selected Cheese40, settings capture is not polled for menu shortcuts, and no-key remains Menu. T2_menu_keyboard_build.log succeeded; T2_menu_keyboard_tests.log:52 Success, exit0. This injects deterministic key predicates rather than claiming a physical keyboard/window test.
