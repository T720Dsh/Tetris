# Unconsumed replay status at session boundaries

StartGame and BackToMenu now reset the GameMode pending replay status, preventing a message not yet consumed by HUD from appearing in a different session. Existing world-level StatusLifecycle test explicitly queues a previous-game message and exercises both transitions. No saved file is changed.

T5_status_clear_build.log succeeded; T5_status_clear_tests.log:50 Success, TEST COMPLETE EXIT CODE0. This clears only unconsumed GameMode messages: already displayed four-second Canvas toast remains governed by its existing expiry. Visual/UI acceptance is not claimed.
