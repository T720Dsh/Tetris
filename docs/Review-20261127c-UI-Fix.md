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

## 补充：鼠标点击已实测确认（2026-11-28）

此前自动化点击未能确证；改为以"设置文件副作用"作为证据（游戏只在点击设置按钮时写 settings.ini）：
- 运行前 `%LOCALAPPDATA%/Tetris3D/Saved/settings.ini` 不存在；代码默认 `bShowGhost = true`。
- Shipping 包 Review-20261127c 中，用系统鼠标事件依次点击"设置"→"幽灵投影: 开/关"，
  窗口确认为前台（foreground=True）。
- 第一次运行后文件出现且 `ghost=0`；第二次相同点击后变为 `ghost=1`。
即：真实鼠标点击能进入设置面板并切换选项，往返两次可逆。测试结束时设置已回到默认值 `ghost=1`。
仍未验证：字体清晰度的目视效果。
