# 投掷载具修复记录（2026-11-14）

本次接通篮球投石车、小鬼投石车、篮球连投车、投冰车与气球投石车的停车投掷流程。使用 work/anime_out 内的完整原始 Fire/Idle 帧，投冰车待机采用 Drive；独立生成 VehicleThrow/VehicleIdle 资源和 zombie_vehicle_clips.h，不改位置耦合的 ZSPR/ZSCLIP 主表。

投掷时使用独立时钟，在原始 fire 事件帧生成弹药；弹药用尽后完成收招才恢复移动。小鬼沿现有空中飞行通道进入场内，飞行中不啃食。篮球车攻击本行最左侧非地刺目标；连投车在各行独立选目标。原始 FireComponentDefinition 内 Catapult 和 Catapow 的弹种均是 Basketball、伤害均为 75；Zambonipult 的弹种是 IceBall、伤害为 100。篮球与冰球贴图直接从原作 Projectile*.ctex 提取。

共用抛射通道修正：空中不提前结算目标格伤害；飞出画面上缘仍继续飞行；根据发射高度和目标屋顶高度计算落地速度。落点附近清醒的普通保护伞可拦截抛射弹。冰球按落点范围伤害并施加冻结及攻速减慢。

资源导出命令：PYTHONPATH=tools python3 -m pvztool.animation.bake_vehicle_throw。运行时使用四帧分页；资源包清单和 VPK 额外资源清单均已接入。Basketball 音效追加到现有常驻 PCM，原有音频样本及偏移保持不变，未来完整生成器的常驻名单也已补入。

验证：pvztool.tests.test_vehicle_throw 编译并运行生产状态函数和生产抛射更新片段，检查事件触发、冻结恢复、最后一轮收招、最后一轮齐射、入场边界、目标消失及上屏外抛物线。逐页核对原帧像素及画布尺寸。PC 与 Vita 编译器对受影响 C 文件的语法检查通过。没有构建游戏、打包或进行真机验证；素材接缝、实际出手位置及手感仍需游戏内确认。

额外全量 zombie_handmade check 未通过，报告包括 Bungi 等其他旧资源与手工层不一致。本次没有改写那些既有资源，也没有执行恢复或更新其哈希以掩盖问题。
