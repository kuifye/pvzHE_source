# T38：潜水海豚、普通海豚、潜水僵尸、撑杆跳审计与重构

目标分支：基于 Draft PR #15 的僵尸行为分支 `refactor/zombie-boss-module-20261121`，不覆盖 T36–T37 渲染 PR #20。提交为 **stacked branch**，保持主线不动。

## 已确认的问题与本轮修复

| 缺陷 | 原因 | 改动 |
|---|---|---|
| 潜水海豚 `ZombieDolphiSN` 上浮动画反复启动 | 旧 `zombie_pool_update()` 每帧看到 `!dolphin && eating && dolphin_eat_t<=0` 就重新赋完整 UpToEat 时长 | `aquatic_dolphisn_up_to_eat` 把一次性上浮计时与持续啃咬区分；`-1` 表示已经完成，上浮期间不结算啃咬，目标解除接触后归零 |
| 海豚入水时动画与普通走路双重位移 | `JumpInWater` 有独立烘焙时序，但原特殊行为在 `dolphin_in_t>0` 时放行 `zombie_walk()`；到点又一次性减去 64 单位 | 入水期间特殊行为独占本帧，64 单位仅完成回调一次 |
| 海豚跳跃跨度过大 | `DolphinJump` 动画期间每帧还有 `x -= spd*1.4*dt`，落地又 `x -=104`，时间按 23 帧/12fps | 跳跃不再叠加逻辑 Walk，保留结束时唯一的 104 单位提交；弧线和跳跃动画时间轴保留 |
| `DolphiSN` 丢失海豚后不算水下隐蔽单位 | 隐蔽判定只认 `ZombieSnorkle*` | 在统一水下目标判定中新增 `ZombieDolphiSN`，并共享普通直伤、灰烬、投射物、敌对僵尸目标过滤 |
| 海豚跃起期间仍可能被正常命中 | 原水下隐藏判定不处理 `dolphin_jt` | 单独加入跃起期间 hitbox 关闭判定，结束后恢复 |
| 撑杆跳 `check` 事件反复判阻挡 | `if (pole_jt >= tev)` 在跃起后的每帧都检测高个植物 | 仅从 `previous_jt < tev` 跨到 `pole_jt >= tev` 的事件帧检测一次 |
| `ZombieRaker`、`ZombieRakerWallnut` 无 Jump 素材仍触发瞬移 | 标为 `TD_ZBF_POLE`，但 `ZSPR` 目录只有 Run 没有 Jump，原逻辑使用默认时长跳过植物 | 起跳前查真实 `zombie_sprite_anim_ev`；没有 Jump 片段时退普通啃食，不做假跳 |

## 代码结构

`battle_zombies.c` 的 `zombie_in_water` / `zombie_pool_update`、`zombie_snorkel_contact`、`zombie_try_dolphin` 已迁往：

- `native/src/battle/battle_zombie_aquatic.c`
- `native/src/battle/battle_zombie_aquatic.h`

CMake 已登记；水域音效、入水水花、进出水深度、潜水僵尸的 Dive/Rise 语义保留。保留独立的 `battle_zombie_pole.c`；只改跳跃进入和事件判定。未新增 `Zombie` 持久化字段，未改 RNG 及植物/僵尸能力调度顺序。

对于密集同屏，`ZombieDolphiSN` 类型名称匹配安排在 `in_pool && !dolphin && !eating` 等低成本门禁之后，避免每颗弹丸对所有僵尸重复做字符串比较。

## 测试和兼容

新增 `tools/host_probe/check_zombie_aquatic_module.py`（源码契约）、`check_zombie_aquatic_host.py`（编译真实水生模块的 C11 宿主集成测试）；扩充 `check_zombie_pole_host.py` 对缺 Jump 资源与一次性 check 事件的检查。并将 `check_zombie_contact_phases.py` 同步到新接口名，保持原阶段顺序断言。

本轮通过 GitHub 接口核对源码、调用点与 CMake。**尚未实际执行这些 Python/C11 宿主测试，未编译 VitaSDK，未做真机验收。** GitHub Actions 配额耗尽，未调用 workflow。

本地有源码时运行：

```sh
python3 tools/host_probe/check_zombie_aquatic_module.py
python3 tools/host_probe/check_zombie_aquatic_host.py
python3 tools/host_probe/check_zombie_pole_module.py
python3 tools/host_probe/check_zombie_pole_host.py
python3 tools/host_probe/check_zombie_contact_phases.py
```

## 进一步审查发现，但本轮未贸然改动

1. 图鉴 `ZombieDolphinMJ` 写着“跳过植物后召唤四名伴舞海豚僵尸”，但现有 `td_dancer.h` 没有它，且 `zombie_try_dolphin` 原路径也没发出召唤事件。这是**尚未实现的专有能力**，需对照杂交版 C# 的召唤事件、行位置、出生骑乘状态再补；直接用舞王普通伴舞逻辑可能在水行错误刷怪。
2. `ZombieSnorkleTanglekelp` / Doom 变体的拖拽由 `zombie_try_tanglekelp` 独立负责，但当前接触调度中先执行潜水上浮；要用原版 C# 的 TanglekelpComponent 顺序确认“是否先上浮再抓取”，以及非水地图兼容策略。
3. `ZombieDolphiSN` 的“潜水行走 -> 只在上浮/啃食时可打”已按图鉴加上门禁；无独立 Sprite 人工逐帧查看前，不宣称实际泳池剪影、合帧与门限完美匹配。
4. `DolphinJump` 的烘焙时长为 23 帧/12fps，逻辑从零起播到整条结束才减去 104 单位；需要真机确认 source 的 jumpOver 事件是否实际发生在更早的中间帧，若是应按事件时刻而不是全片结尾提交。不要凭视觉猜新常数。

## 真机验收要点

在泳池/浅水混合关，逐个刷新五只海豚系类型、三只潜水类型、撑杆与 Raker 两类，检查：（1）入水不双重滑步；（2）海豚弧线和落点同帧；（3）丢海豚后潜行不被直线弹命中；（4）上浮只播一次，再连续啃食；（5）潜水刚上浮时才重新受普通子弹伤害；（6）撑杆 check 只触发一次；（7）无 Jump 条的 Raker 不瞬移；（8）200–300 只同屏没有新的槽位回退。
