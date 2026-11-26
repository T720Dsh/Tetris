# T3 倒角方块几何候选（未接入生产）

新增TetrisBlockGeometry.h：原创纯头文件构建倒角盒候选，生成位置/法线/UV/索引，不改现有AddCube生产路径。候选网格只在图像审查和材质确定后接入，避免自动化通过被误称为视觉通过。

T3_geometry_build.log编译成功；T3_bounds_build.log/T3_bounds_tests.log中BevelMeshCandidate与既有测试共26项全部成功，exit=0。新增零/负倒角输入均安全返回空网格。测试验证96顶点、324索引、有限位置、单位法线、UV范围、三角形非退化和外向绕序。当前没有PBR材质、LOD、Niagara事件或截图，不能宣称T3完成。

运行时选择器已移除Shipping专属DesktopPlatform：Windows Comdlg32只依赖项目公共系统库，Development/Shipping双目标编译成功；选择器交互仍需实机测试。
