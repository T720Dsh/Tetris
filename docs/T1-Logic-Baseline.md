# T1 逻辑基线与安全修复（进行中）

UE5主线 D:/tetris3d_repo，HEAD 2cf1cb7，开工工作区干净。本轮未触碰Python旧线和D:/UE_Tetris3D未提交修改，不推送。SPIKE源码已收口并保留待视觉审查；本阶段仅修改Tetris一个项目。

## 审查发现

- CanPlace检查gy<0但不拒绝gy>=BoardH：空棋盘HardDrop及幽灵预览while可能无限下移。不要启动AutoPlay或运行HardDrop复现卡死；用单次CanPlace有界断言验证。
- CanPlace、FillCells、Lock均忽略Rot。TryRotate只改状态，没有让占用格跟随旋转。
- ScoreForClear的零消行走默认800分分支。
- 消多行逐个搬移时原始行号可能失效；T-spin没有last-rotation/mini分类；模式目标和DAS/ARR仍需进一步独立检查。

## 本阶段范围

新增四项UE Automation：初始化/形状/7-bag/Hold正常行为基线，以及底边界、零消行分数、I方块旋转占格契约。不调用无限循环，不创建游戏世界，使用Editor NullRHI自动化。前三类缺陷契约可能失败；不能为得到全绿修改断言或标记为预期成功。

构建日志Saved/Logs/T1_build.log：Tetris3DEditor Win64 Development成功，MaxParallelActions=4，TEMP/TMP放D:/ue-temp。测试日志Saved/Logs/T1_baseline_tests.log：四项运行完成，Baseline通过，FloorBoundary/RotationGeometry/ZeroLineScore三项失败；TEST COMPLETE EXIT CODE=-1，进程exit=255。没有超时或运行HardDrop。失败分别确认底部越界被接受、旋转I方块仍只占1行、零消行得到800分。此为预修复红灯基线，不是游戏达到可玩或测试全绿。

本轮只增加测试，没有修改生产逻辑；下一阶段先修底边界再考虑启动游戏。

## 第二阶段：底边界与零消行最小修复

- CanPlace拒绝底边界外及无效类型；HardDrop先检查当前位置，并增加BoardH显式迭代上限。
- ScoreForClear零消行得分改为0，重置combo/输出B2B标志但保留已有B2B链；未实现完整T-spin/mini计分。
- 新增BoundedDrop测试：7种方块下落距离有界、落点合法、不能继续下降、重复硬降不移动，无活动方块不下降。
- 构建Saved/Logs/T1_safety_build.log成功。最初多条RunTests命令只执行首项BoundedDrop，不能按exit=0宣称三项通过；已改为单条完整测试族命令。
- 完整结果Saved/Logs/T1_safety_all.log：5项中FloorBoundary、ZeroLineScore、BoundedDrop、Baseline通过，RotationGeometry仍失败，exit=255。保留红灯、不禁用断言。

复现：UnrealEditor.exe Tetris3D.uproject -NullRHI -unattended -nosplash -ExecCmds="Automation RunTests Tetris3D.Tests; Quit"。测试带180秒外层超时，只终止本任务子进程。未运行图形/AutoPlay。

下一阶段修复旋转几何并扩展SRS方向/边界、锁定/消行、模式目标测试。尚未达到上市级，不进行改名或发布。
