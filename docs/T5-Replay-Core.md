# T5 内存回放核心（尚未接入玩家录制）

新增TetrisReplay.h：版本1、模式、种子和解析后的模拟命令序列。Advance记录模拟delta，其他命令对应左右移、软降、旋转、硬降和Hold，软/硬降得分与当前Actor策略一致。Play先验证完整序列，再生成局部结果，拒绝时不修改Out。最大10万命令、每次Advance最多1秒、总时长最多1小时。

T5_replay_build.log编译通过；T5_replay_tests.log显示33项Success，TEST COMPLETE EXIT CODE=0。新增测试验证同种子命令执行结果与Play一致，并拒绝未知版本/模式/动作、非法delta及非Advance携带时间。注意Live对照也使用同一Apply分发器，这只能证明播放编排一致性，不能证明生产Actor已经录制或与硬件输入完全等价。

尚无磁盘序列化、实时录制、播放界面、版本迁移、内容校验和跨引擎版本兼容；GameMode七模式完成/暂停状态机也未纳入回放。此为隔离核心模块，无生产输入行为改变，不称为T5完成。
