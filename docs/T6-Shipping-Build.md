# Shipping build validation

Base commit: 1a6f8ca. Game Development build succeeded (Saved/Logs/T6_Development_build.log). Initial Shipping build failed with missing DesktopPlatform precompiled manifest and non-redistributable module warning (Saved/Logs/T6_Shipping_build.log, exit 6).

Initial project-only workaround excluded DesktopPlatform only for Shipping. That temporary workaround is superseded:  Shipping now uses a project runtime Windows common-dialog picker (Comdlg32) for PNG/JPG/JPEG/BMP; Development and Shipping no longer depend on the non-redistributable DesktopPlatform module. The picker validates extension and file existence before saving/applying. This is compile/test verified; actual interactive picker usability and visual acceptance remain untested. No engine build rules or global settings were changed.

Fixed Shipping build: Saved/Logs/T6_Shipping_fixed_build.log, Result: Succeeded, exit 0, 59.15 seconds. Command: bundled dotnet + UnrealBuildTool.dll Tetris3D Win64 Shipping -Project=D:/tetris3d_repo/Tetris3D.uproject -MaxParallelActions=4 -NoUBA. TEMP/TMP were process-local D:/ue-temp.

Subsequent Cook/package verification on source a9fb60f succeeded: Saved/Logs/T6_Shipping_package_a9fb60f.log reports BUILD SUCCESSFUL and AutomationTool ExitCode=0. New ignored archive PackedT6-a9fb60f/Windows, 30 files, 590959016 bytes (about 564 MiB), without replacing any old archive. Inner Shipping exe SHA256 C8FB8A060705FC2CD065BDDACF07D906E576B7FE9FFD46FEA79B1CB5C8A0CAC8.

Reproduce with RunUAT.bat BuildCookRun -project=D:/tetris3d_repo/Tetris3D.uproject -noP4 -platform=Win64 -clientconfig=Shipping -ubtargs=-MaxParallelActions=4 -cook -build -stage -pak -archive -archivedirectory=D:/tetris3d_repo/PackedT6-a9fb60f (use a fresh directory; do not overwrite). TEMP/TMP and local DDC were process-local on D; proxy bypass applied only to build process.

A short launch probe started the archive launcher for 8 seconds: process stayed alive but MainWindowHandle=0; it was then stopped by this task. No remaining Tetris3D process was found. This is inconclusive (launcher survival is not proof of rendered startup); it is NOT a PASS for standalone rendering. No screenshot was inspected.

New archive from source 6d10e97: Saved/Logs/T6_Shipping_package_6d10e97.log reports BUILD SUCCESSFUL and AutomationTool ExitCode=0. PackedT6-6d10e97/Windows contains 30 files / 591045048 bytes; inner Shipping exe SHA256 77549790A7329D59CEDC6E6A4BA7B1A4AE91A0A3B1576AE4CA0B82871DF3B4EA. T6_picker_tests.log has 25 project tests Success and exit 0.

Latest archive from source 2b6761b: Saved/Logs/T6_Shipping_package_2b6761b.log reports BUILD SUCCESSFUL, exit=0. PackedT6-2b6761b/Windows has 30 files / 591036856 bytes; inner Shipping exe SHA256 2605536A7E2F9FE85863A565A8217B9664F53E56C23488F5755812174F2FEE96. Includes the deferred input rebind fix. No old archive was overwritten; no new startup/quit success is inferred from packaging.

Direct inner-exe probe (6d10e97 archive): process remained alive 15s, MainWindowHandle=6884102, title Tetris3D, Responding=True, WorkingSet=778223616 bytes. CloseMainWindow did not exit within the follow-up wait; the task terminated only its own process. This proves a responsive window was created, but not menu/scene visual correctness or graceful shutdown. Picker interaction, seven-mode gameplay, screenshots and visual acceptance remain unverified. No Release or push; do not call the archive sale-ready.
