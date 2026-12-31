# 第 7 轮实验脚本

记录函数级单元重组与 ICF 折叠实验。全部在 CI 镜像内运行。

| 脚本 | 问题 | 结论 |
| --- | --- | --- |
| `split_plan.py [--from va] [--to va] [--json out]` | 哪些候选对象可以整文件合并进原版单元，哪些必须在函数级拆分 | 以 `build/evidence/round6/blocks.json` 统计：467 个对象中 324 个整文件落入一个块、143 个跨块；20 个角色对象各把 1–3 个名称分散到 14 个跨角色块 |
| `unit_pilot.py --variant=NAME=@spec … [--block=LO,HI] [--flags=MODULE] [--print]` | 按函数级拼装一个原版单元，字节是否不变、COMDAT 次序与原版差多少 | spec 行：`include 路径`、`text …`、`keep src/x.cpp A::B …`（文件的包含、全局量、显式实例化、静态辅助函数，再按给定顺序只放指定定义）、`keephdr`（只放前三类）。`--block` 给出与原版块的名称覆盖、逆序对与最长连续段；`.order.txt` 列出单元输出 |
| `run40.sh`、`run40b.sh` | VC8 单元内什么函数被推迟、多态类构造/析构/虚表放在哪里 | 不写 vptr 的非模板函数按源码顺序；多态类外部构造、析构、`_G` 与虚表成组置于所有源码顺序函数之后（与源码位置无关）；引用模板的函数推迟到闭包之后；全局动态初始化最后 |

证据文件在 `build/evidence/round7/`：`run40.out`、`run40b.out`、`split_plan_420000_7e0000.txt`、
`split_plan.json`、`select_v1.out`、`select_v2.out`、`select_v3.out`、`select_v*.order.txt`、
`select_v2.align.txt`、`select_block.txt`、`select_v*.spec`。

选择画面块 `0x4215a0–0x425ce0` 的三份 spec：v1 只含登记的外部定义与 `template class CEffectManager<CSelectObject>;`；
v2 在末尾、v3 在 `Detach` 之后加入一段无人引用、使用 `vector<FrameData>::assign/push_back/insert` 的函数。
三份都用 effects 模块标志编译，所有登记名称与候选对象逐字节相同；v1 输出 57/98 个块内名称，v2/v3 输出 75/98 个且次序逐行相同。
