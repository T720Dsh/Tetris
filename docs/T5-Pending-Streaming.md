# Streaming pending diagnostics

CountPending no longer allocates every pending filename with FindFiles. It uses non-recursive IterateDirectory and stops once the requested capped count is reached; zero/negative bounds return without enumeration. List also returns immediately for zero/negative bounds. Pending diagnostics remain non-destructive and capped at128.

Expanded SafeList test creates a unique synthetic pending fixture, verifies cap1 returns1, cap128 remains bounded, and reads back the unchanged fixture. It retains the fixture in ignored Saved/Replays. T5_pending_stream_build.log succeeded; T5_pending_stream_tests.log:50 Success, TEST COMPLETE EXIT CODE0.

This bounds application-side filename storage for pending counting and stops at enough matches. It does not bound wall-clock IO when few matching files exist, or claim replay List/ListMetadata enumeration is bounded; those still collect names for global alphabetical sorting. No UI or release gate closed.
