# Candidate assets excluded from distribution

Audit found DirectoriesToAlwaysCook=/Game would include ignored local ArtCandidates; gitignore does not exclude cook content. Added project packaging DirectoriesToNeverCook=/Game/ArtCandidates, preserving existing four production assets. No engine/global changes.

Built fresh PackedT6-candidate-exclusion/Windows (old archives untouched). BuildCookRun completed BUILD SUCCESSFUL/AutomationTool ExitCode0,30files591398840bytes. Inner Shipping exe SHA256 E31E80C95039F05E1E6FE7B4956B8087074AE2777F7CD5A9C128527DAD1E1C49.

UAT ignored the requested log argument location: actual evidence is C:/Users/dsh/AppData/Roaming/Unreal Engine/AutomationTool/Logs/D+Epic+UE_5.8/Log.txt and Cook-2026.11.26-18.52.52.txt; no Saved/Logs/T6_candidate_exclusion_package.log was created. FinalCopyWin64_UFSFiles.txt includes M_Block, no ArtCandidates/Ceramic matches. This examines cook/stage container inputs, not only exterior archive file names.

A direct inner Shipping launch probe ran 12 seconds: pid5552, hwnd1968992, title Tetris3D, Responding=True, working set851382272; only this task-owned process was stopped. A second probe sent CloseMainWindow after 8 seconds: hwnd11666808, close_sent=True, exited=True, exit0 within15 seconds. This confirms normal window close, not menu/scene visual correctness or gameplay. Archive has not been visually reviewed; no Release/push/sale-ready claim. Candidate preview remains Development Editor-game only; packaged Development would also need explicit review/testing before inclusion.
