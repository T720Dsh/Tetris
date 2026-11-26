# T6 real rendered startup smoke

Added Development-only `-StartupSmoke` mode. It starts a selected mode, waits for real rendered game frames, asserts BoardActor is the view target, state is Playing, board has an active valid piece and procedural mesh vertices, requests a screenshot, then requests a bounded exit. It does not auto-play or claim a win. Shipping code is unaffected by the smoke branch.

Commands run serially with 1280x720 windowed rendering:
```powershell
UnrealEditor.exe Tetris3D.uproject -game -StartupSmoke -AutoPlay=<0..6> -windowed -ResX=1280 -ResY=720 -unattended -nosplash -ABSLOG=Saved/Logs/T6_startup_mode<mode>.log
```

Isolation follow-up: a permanent smoke-session flag now suppresses settings, records and explicit replay persistence through the asynchronous screenshot/exit wait. Simulation freezes only after the pass/fail checkpoint while engine exit timers continue. Real rendered mode5 run (T6_smoke_isolation_run.log) passed and exited0; before/after settings.ini and records.ini hashes were unchanged, and replay count stayed83. The existing files were read/hash-checked only. T6_smoke_isolation_build.log succeeded; T6_smoke_isolation_tests.log has43 Success, exit0. No visual quality claim.

Earlier all seven modes 0..6 logged `STARTUP SMOKE: PASS`, real frames ~393–416, vertices 2224 (Cheese40 4168), exit=0. Seven PNGs were generated in Saved/Screenshots/WindowsEditor/startup_smoke_mode_*.png; dimensions/files alone do not prove visual quality. Current model cannot read images, so visual review remains pending. This is a real rendering startup/scene initialization gate, not gameplay completion or 60 FPS proof.
