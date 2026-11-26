# T1 T-spin与计分契约

输入实现提交934ba81，当前分支未推送。最后成功旋转为当前活动块的资格状态，成功平移/有距离硬降取消资格；失败/零位移不取消。spawn/hold/lock清理，O不授予资格。当前自动重力也经TryMove，实际下降会取消资格，这是本项目明确策略，不宣称所有竞速方块规则变体一致。

T方块pivot(1,2)四角至少3个被占，按朝向前角判断Full/Mini；90度第5个SRS测试可升级Full，180保留自定义踢墙且不享该升级。Lock在写入前分类，输出LastTSpinKind供后续反馈。

计分：普通1/2/3/4行100/300/500/800，Full 0/1/2/3行400/800/1200/1600，Mini 0/1/2行100/200/400，乘等级。困难消行（四行或Tspin消行）维持B2B并在链后增加50%基础分，普通消行中断，无消行保留链但断combo；combo第2次消行起增加50*combo*等级。不含Perfect Clear或其他未实现规则。

新增3项测试：分类及Lock保留mini零清、B2B/Combo分数、动作资格取消/保留。曾发生代理并发覆盖测试文件，已恢复root版本，代理停止后对冻结源码重新编译和执行，首次并发期间结果不作为最终证据。

最终日志Saved/Logs/T1_scoring_frozen_build.log与T1_scoring_frozen_tests.log：编译成功，24个项目测试Result=Success，TEST COMPLETE EXIT CODE=0。此前未覆盖所有朝向槽位/真实第五踢墙到消行路径。后续T1_spin_paths_build.log成功，T1_spin_paths_tests.log中46项全部Success：新增四朝向前角Full/Mini与无旋转拒绝矩阵，并用真实TryRotate（不手设资格）→零距离HardDrop→Lock完成两次Tspin单消，验证800/1250分和B2B链。依然未覆盖真实第五踢墙升级到消行的端到端路径，不把这些测试称为完整Guideline或上市级验收。
