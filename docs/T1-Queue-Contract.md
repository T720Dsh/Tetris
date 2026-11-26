# Next queue and Hold correctness

Static audit found NewGame allocated the first bag item to Next but skipped it when spawning after Lock; Lock then set Next=Cur instead of preserving a true future preview. Empty Hold also bypassed preview. No HUD renderer used a separate queue despite the old comment.

Fix: current starts at first bag item, Next at second; Lock and empty Hold consume Next then draw a replacement preview; populated Hold swap preserves preview and BagIdx. Init-only Lock callers fall back to drawing a current piece if no preview is set.

Added PreviewAndHold: verify opening bag order, 20 locks across bag boundaries, empty Hold consumes shown preview, populated Hold does not consume queue. Existing lock timing fixture now supplies Next.Type=2 to match production NewGame state; no timing assertions weakened. Initial queue integration exposed this missing fixture preview and failed GroundedDelay (T1_queue_tests.log); corrected lifecycle handling and explicit fixture state before final regression.

Follow-up: shared TetrisPieceQueue::Draw/ConsumePreview now owns NewGame/Lock/empty-Hold queue advancement. This fixes Init-only empty Hold spawning Type=0 and removes duplicate refill branches. New SevenBagAndInitHold verifies twenty consumed seven-bags (all seven types exactly once) plus missing-preview Hold recovery. T1_queue_shared_build.log succeeded; T1_queue_shared_tests.log: 29 project tests Success, exit=0. RNG policy remains global FMath; deterministic replay still not implemented.

Earlier T1_queue_fixed_build.log succeeded; T1_queue_fixed_tests.log: 28 project tests Success, TEST COMPLETE EXIT CODE=0. This is model-state correctness, not visible HUD preview rendering acceptance; HUD currently labels Next/Hold without drawing piece thumbnails. No graphic or packaged acceptance claimed.
