# Terminal command dispatch and hard-drop feedback

GameMode now rejects commands when Board is game-over, cleared or Blitz-expired, even before its presentation State transitions to Result. Rejected terminal harddrop returns false with zero distance and does not append recorder commands. BoardActor respects failure and updates Result without playing misleading drop/lock/clear effects.

Expanded production world fixture verifies expired harddrop leaves score/piece count and recorder count unchanged, returns distance0, and UpdateState reaches Result. Persistence is suppressed in the fixture; no user records rewritten. T2_terminal_dispatch_build.log succeeded; T2_terminal_dispatch_tests.log:54 Success, exit0. No audible/physical keyboard/visual acceptance claimed.
