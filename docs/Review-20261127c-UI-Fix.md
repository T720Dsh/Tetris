# Tetris 验收反馈修复 — 2026-11-27

用户反馈：界面看不到、字体很模糊、点击无反应。

## 已定位的根因与修复

### 1. 画面与字体模糊（已修复并实测确认）
进程 DPI 感知为 0（unaware）。显示器 2560x1600 @150% 缩放时，引擎按逻辑尺寸渲染后由
Windows 位图拉伸到物理像素，整个画面连带文字都被放大模糊。

修复：Config/DefaultEngine.ini 增加 [/Script/Engine.UserInterfaceSettings] bAllowHighDPIInGameMode=True。

实测证据（同一台机器、同一命令行 -windowed -ResX=1280 -ResY=720）：
- 修复前：client 1280x720 -> 窗口物理 1944x1139，dpi_awareness=0，window_dpi=96
- 修复后：client 1280x720 -> 窗口物理 1302x776，dpi_awareness=2（per-monitor），window_dpi=144

### 2. 文字渲染（已修改，未经人工目视确认）
HUD 原先用 GEngine->GetMediumFont() 的位图字体按倍数缩放，中文在高分屏下发虚。
改为 FCoreStyle 默认复合字体（矢量光栅化，含 CJK 回退）配合 FCanvasTextItem，
字号随视口高度按 1080p 基准换算，并加轻微阴影提升对比。

### 3. 鼠标点击无反应（已修改，自动化点击未能确证）
两处配置使光标被永久捕获锁定，画布按钮拿不到可用的鼠标位置：
- DefaultInput.ini：bCaptureMouseOnLaunch True -> False
- DefaultViewportMouseCaptureMode CapturePermanently_IncludingInitialMouseDown -> CaptureDuringMouseDown
- DefaultViewportMouseLockMode LockOnCapture -> DoNotLock
- TetrisGameMode::BeginPlay 显式 SetInputMode(FInputModeGameAndUI)，不锁定、不隐藏光标

## 验证与未验证
- 已验证：Editor/Shipping 编译通过；Automation 56 项全部通过，0 失败；Shipping 打包成功；
  DPI 感知与窗口物理尺寸实测前后对比如上。
- 未验证：我用 SendInput 合成点击做自动化验证时，窗口无法稳定取得前台焦点，
  点击未能被游戏接收，因此"点击已修复"目前只有代码与配置层面的依据，
  需要你用真实鼠标在新包里确认。字体清晰度同样需要人眼确认（我无法查看截图）。

新包：D:/tetris3d_repo/Review-20261127c/Windows/Tetris3D.exe（旧包保留未删除）。
