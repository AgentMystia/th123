# 角色动作初始化

[角色与对象池](fighters.md) · [函数地址表](../config/fighters.csv) · [运行测试](../tests/fighters/action_test.cpp)

## 调用顺序

[`AttackObject::SetAction`](../src/battle/playback.cpp) 的两个重载都先选择动作、序列和帧，再调用虚函数 `InitializeAction`。角色此时可以根据技能等级改选序列，也可以立即推进动画。各角色未覆盖的动作转入 [`CharacterEx::InitializeCommonAction`](../src/battle/common_init.cpp)。

[通用操作](../src/fighters/action_start.h)区分几组容易混淆的状态。地面攻击只在 `preserve_speed` 未置位时停下。`ResetShotCounters` 清零槽位 0、1、3，`ResetCounters` 还清零槽位 4。两者都保留槽位 2。不同招式会单独写入其他槽位。`unknown_7f4[0]` 和爱丽丝的 `unknown_8bc` 可观察到多处读写，命名暂保留偏移。

## 已核对的角色

| 角色 | 入口 | 字节 | 运行测试覆盖的分支 |
| --- | --- | ---: | --- |
| [爱丽丝](../src/fighters/alice_actions.cpp) | `005235e0` | 2,392 | 动作 507 将两轴速度缩至四分之一，保留槽位 2。565 和 567 分别设置和清除同一标记 |
| [文](../src/fighters/aya_actions.cpp) | `0067c3b0` | 2,843 | 动作 408 首次进入就推进动画，减速后横向速度下限为零。562 将两轴速度缩至十分之一 |
| [小町](../src/fighters/komachi_actions.cpp) | `00656d20` | 2,656 | 动作 415 保留槽位 4，414 清零。动作 525 和 526 的命中上限分别为 8、12 |
| [美铃](../src/fighters/meirin_actions.cpp) | `0072d0f0` | 2,590 | 技能槽 0 从二级升到三级后，动作 500、501 的起始序列由 0 改为 3 |
| [早苗](../src/fighters/sanae_actions.cpp) | `0074b5c0` | 2,862 | 动作 214 保留原速度，217 清零。400 与 416 分别取消两种支援状态 |

长度包含函数末尾的跳转表、索引表和表前对齐。某些角色的故事动作 797 和 798 调用相同的起跳逻辑。将它们写成相邻标签会改变 VC8 生成的分支树，因此保留两个入口，共享具名操作。

## 运行核验

测试构造四个相连的单帧序列，每帧时长依次为 5 至 8。通过 `ResetRound` 和 `SetAction` 进入动作，检查角色状态、当前帧和时长。切换序列时，帧指针与时长由正式播放逻辑更新。音效使用记录调用的替身，图像使用测试句柄，无需载入角色素材。测试只覆盖动作入口及其直接副作用，后续逐帧更新另行核对。
