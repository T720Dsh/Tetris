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

## 第三阶段：旋转几何一致性

统一RotatedCell用于CanPlace、FillCells和Lock；O方块保持不变；Lock先校验位置，避免越界写入。保持现有4×4出生态矩阵，不能据此宣称完整SRS旋转中心/双向踢墙已经正确。

新增RenderingCollisionLockAgree遍历7种方块×4个旋转态，验证每态4格、显示占格可阻挡碰撞、锁定写入同样的格子及无消行不加分；另验证非法锁定不会计入Pieces。

最终日志Saved/Logs/T1_geometry_build.log与T1_geometry_tests.log：编译通过、6/6测试通过、TEST COMPLETE EXIT CODE=0。原三项红灯均已转绿；没有图形试玩或七模式通关证据。

## 第四阶段：多行压缩

新增AdjacentAndSeparated覆盖相邻两行和间隔两行同时消除。旧实现6项成功、该项失败：幸存格应为5却残留7，总格数应为5却为14。红灯日志Saved/Logs/T1_lines_baseline_tests.log，exit=255。

将逐行按旧索引移动替换为从底向上单次压缩：跳过FullRows，将幸存行保持顺序复制到写游标，顶部补零。修复后日志Saved/Logs/T1_lines_fixed_build.log和T1_lines_fixed_tests.log：编译通过，7/7测试成功，exit=0，无修改断言或反复空重跑。

## 第五阶段：显式模式目标

审查发现Sprint100使用(枚举序号+1)*20，实际在60行结束。新增TetrisModeRules.h，将七模式的行数/时间目标显式列出，并让GameMode生产判断调用同一纯逻辑；不改变成绩落盘与结果界面路径。

SevenModeBoundaries覆盖七模式门槛前一行/正好达标、只有Blitz在120秒结束、Endless无行数目标、Sprint100在60行不结束。此项是代码审查发现后修复及回归，未宣称有预修复运行红灯。日志Saved/Logs/T1_modes_build.log、T1_modes_tests.log：编译通过，8/8测试通过，exit=0。

## 第六阶段：双向踢墙选择与坐标转换

补充JLSTZ/I逆时针四个过渡表，按起始状态和方向选择；90度旋转将标准表向上Y转换为棋盘向下行号。非法旋转输入返回false，O保持不变，180度仍为旧自定义策略。当前4×4几何中心未改，不宣称完整标准SRS。

新增三项Automation覆盖I/JLSTZ全部有向90度过渡、四次回转、7个左右墙/底边夹具、非法方向/O/180契约。集成后日志Saved/Logs/T1_srs_build.log与T1_srs_tests.log：编译通过，11/11成功，exit=0。

## 后续手感审查发现

- DAS/ARR已实际接线，但每帧最多重复一次，ARR=0未实现到墙语义，帧率依赖待修复。
- GameMode调用Core Tick，Actor又对LastFall推进重力，存在重复推进；应统一模拟时钟。
- 核心与Actor碰地分支均没有真正锁定延迟，当前明确Lock入口主要为硬降。
- 键位重绑保存后未刷新已有InputComponent；设置界面没有DAS/ARR项。

## 第七阶段：统一重力时钟

只由GameMode调用FTetrisCore::Tick推进Elapsed/LastFall；移除BoardActor重复推进重力的代码，Actor保留输入和渲染。源码grep确认LastFall累加仅剩Core一处。新增SingleGravityClock测试覆盖部分间隔、不足/完整间隔、余数保留和GameOver冻结。日志Saved/Logs/T1_clock_build.log、T1_clock_tests.log：编译通过，12/12测试成功，exit=0。

## 第八阶段：接地锁定延迟

核心新增LockTimer=0.5秒、LockResets上限15、PendingTickTime和有界事件积分。空中时间只推进LastFall，落地后的实际时间才推进LockTimer；成功接地横移/实际旋转可重置计时，失败输入/O和非法方向不消耗次数；离地不补预算。spawn/hold/lock清理计时，非有限/负delta不推进，极端delta每次最多512事件且不丢排队时间。

GameMode在Pieces变化时播放lock/clear反馈；Actor不重新推进时钟。新增Lock测试覆盖接地0.5秒、帧分片等价、15次预算、失败输入、离台、生命周期和非法delta。

日志Saved/Logs/T2_lock_build.log、T2_lock_tests.log：编译成功，17项测试全部成功，exit=0。仍未完成玩家可调锁定参数、DAS/ARR设置界面、完整T-spin/mini、真实七模式/图形试玩。

## 第九阶段：JLSTZ旋转中心

JLSTZ改为围绕现有出生态3×3区域中心(1,2)旋转，I仍为(1.5,1.5)，O保持不变。碰撞/显示/锁定继续共用占格查询，查询越出4×4区域返回空格。新增TPivotCoordinates，明确列出T方块4个朝向的独立坐标，不从生产helper生成期望值。原右墙T夹具因中心改变调整为从x=8踢到x=7，仍需真实踢墙才能成功。

日志Saved/Logs/T1_pivot_build.log和T1_pivot_tests.log：编译成功，21项UE测试成功，exit=0。保留180度自定义踢墙策略，不宣称完整Guideline计分或T-spin已正确。
