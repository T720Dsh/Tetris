# T1 逻辑基线（进行中，未改生产逻辑）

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

后续先依据实测失败修复最小正确性缺陷，再扩展SRS方向/边界、锁定/消行、模式目标测试。尚未达到上市级，不进行改名或发布。
