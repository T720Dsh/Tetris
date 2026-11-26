# T3 倒角方块开发预览（默认未启用）

TetrisBlockGeometry.h生成原创倒角盒候选，位置/法线/UV/索引共用。BoardActor现可通过Development参数-BevelPreview启用：活动块、堆积块和Ghost使用缓存的归一化倒角拓扑；默认和Shipping保持原AddCube画面不变。只调整渲染网格，不改棋盘碰撞或规则。

预览命令：UnrealEditor.exe D:/tetris3d_repo/Tetris3D.uproject -game -BevelPreview。需要正常进入一局才能观察；不使用AutoPlay宣称通关。T3_preview_build.log编译成功，T3_preview_tests.log中26项核心/几何测试成功，exit=0。这不代表已运行预览或目视审查：截图能力不可用，尚未通过视觉验收。每块108三角形、96顶点；缺少PBR贴图、LOD和静态网格资产，不能把开发预览算上市建模。

T3_geometry_build.log编译成功；T3_bounds_build.log/T3_bounds_tests.log中BevelMeshCandidate与既有测试共26项全部成功，exit=0。新增零/负倒角输入均安全返回空网格。测试验证96顶点、324索引、有限位置、单位法线、UV范围、三角形非退化和外向绕序。当前没有PBR材质、LOD、Niagara事件或截图，不能宣称T3完成。

切线补验：候选每顶点新增与法线正交的单位切线，BoardActor仅在-BevelPreview中提交完整Normals/UV/Tangents。T3_tangents_build.log编译成功，T3_tangents_tests.log中26项全部成功；尚未验证法线贴图外观或默认启用。

运行时选择器已移除Shipping专属DesktopPlatform：Windows Comdlg32只依赖项目公共系统库，Development/Shipping双目标编译成功；选择器交互仍需实机测试。
