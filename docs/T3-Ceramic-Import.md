# 原创陶瓷候选 UE 导入与独立图验证

三张生成贴图和一个候选材质保存在本机 Content/ArtCandidates/CeramicV1，默认场景不变，二进制未纳入提交。脚本保留在SourceArt，可重复生成到不存在的候选目标；已有目标拒绝覆盖。

首次引擎运行在保存前因脚本all(connections)检查失败，日志T3_ceramic_import.log保留；当时glob确认没有候选资产落盘。不能把失败原因确定为API返回void：引擎头声明返回bool。随后取消返回值汇总，完成导入，并用独立只读脚本重新加载实际保存材质，确认BaseColor Multiply、Normal RGB及AO/Roughness/Metallic分别R/G/B，颜色空间和压缩设置符合候选设计。首次连接返回不一致原因仍待调查，不作为最终接线证据。

T3_ceramic_import_fixed.log: CERAMIC IMPORT PASS、exit0。T3_ceramic_verify.log: CERAMIC GRAPH PASS、exit0；结构报告Saved/Logs/T3_ceramic_graph.json。此为NullRHI结构验证，不代表着色器实机Cook/光照正常。随后Development真实渲染以 -StartupSmoke=0 -BevelPreview -CeramicPreview运行：日志T3_ceramic_preview_run.log显示候选材质实际应用、STARTUP SMOKE PASS，2800顶点，exit0；这证明加载和场景初始化，不证明色泽、法线、粗糙度、mipmap、拼接或商业美术质量。T3_ceramic_preview_tests.log中46项核心测试成功。未运行视觉验收、未导入外部资产、未改系统/插件持久配置。Normal绿通道方向仍需实际切线/光照检查。
