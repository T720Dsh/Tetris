# Shipping build validation

Base commit: 1a6f8ca. Game Development build succeeded (Saved/Logs/T6_Development_build.log). Initial Shipping build failed with missing DesktopPlatform precompiled manifest and non-redistributable module warning (Saved/Logs/T6_Shipping_build.log, exit 6).

Project-only fix: DesktopPlatform dependency and includes/calls are excluded for Shipping. Development retains the existing picker. Shipping currently has no in-game custom-background picker; a saved settings.ini path remains available. This is a temporary functional gap, not a completed release feature. The existing button must receive a proper runtime picker before commercial release. No engine build rules or global settings were changed.

Fixed Shipping build: Saved/Logs/T6_Shipping_fixed_build.log, Result: Succeeded, exit 0, 59.15 seconds. Command: bundled dotnet + UnrealBuildTool.dll Tetris3D Win64 Shipping -Project=D:/tetris3d_repo/Tetris3D.uproject -MaxParallelActions=4 -NoUBA. TEMP/TMP were process-local D:/ue-temp.

Compile-only result. Cook, standalone startup, picker interaction, seven-mode gameplay and visual acceptance are NOT verified by this build. No Release or push performed.
