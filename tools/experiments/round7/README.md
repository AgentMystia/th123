# 第 7 轮实验脚本

记录函数级单元重组与 ICF 折叠实验。全部在 CI 镜像内运行（`./ci bash tools/experiments/round7/<脚本>.sh` 或 `./ci python3 …`）。

| 脚本 | 问题 | 结论 |
| --- | --- | --- |
| `split_plan.py [--from va] [--to va] [--json out]` | 哪些候选对象可以整文件合并进原版单元，哪些必须在函数级拆分 | 以 `build/evidence/round6/blocks.json` 统计：467 个对象中 324 个整文件落入一个块、143 个跨块；20 个角色对象各把 1–3 个名称分散到 14 个跨角色块 |
| `unit_pilot.py --variant=NAME=@spec … [--block=LO,HI] [--flags=MODULE] [--print]` | 按函数级拼装一个原版单元，字节是否不变、COMDAT 次序与原版差多少 | spec 行：`include 路径`、`text …`、`keep src/x.cpp A::B …`（文件的包含、全局量、显式实例化、静态辅助函数，再按给定顺序只放指定定义）、`keephdr`（只放前三类）。`--block` 给出与原版块的名称覆盖、逆序对与最长连续段；`.order.txt` 列出单元输出 |
| `run40.sh`、`run40b.sh` | VC8 单元内什么函数被推迟、多态类构造/析构/虚表放在哪里 | 不写 vptr 的非模板函数按源码顺序；多态类外部构造、析构、`_G` 与虚表成组置于所有源码顺序函数之后（与源码位置无关）；引用模板的函数推迟到闭包之后；全局动态初始化最后 |
| `block_pilot.py [--from LO] [--to HI] [--json out]` | 对每个原版块自动做函数级拼装（只含原版在该块有定义的外部定义，按原版顺序；RTM `undname.exe` 反修饰），字节是否不变 | `build/evidence/round7/block_pilot.json`：329 块中 307 块编译成功、241 块有可比较名称且全部相同、1 块没有可比较名称，98 处改变（49 处是 `fabs` 的模块标志差异，其余是 `~CHandleManagerEx<T>` 的 `/DTH123_MATCH_RETAIL_LAYOUT`、角色 `Update` 等的内联可见性），14 块编译失败（字符串含转义引号被截断、`battle_loader.h` 内联与 .cpp 重复定义） |
| `tu_infer.py --boundaries2/--segments2` | 用“多态构造组之后重新出现头文件内联函数”作单元边界 | 游戏区只标出 5 处（放宽 26 处，多为端组内部误报），召回率低；第 9 轮恢复首段后合并为 334 块，覆盖 3,405 个名称 |
| `esi_map.py EXE MAP` | 真 `/LTCG` 链接输出的 ESI/ECX 入口约定是否与原版一致 | 73 个 GL 对象的真 `/LTCG` 链接里 935 个登记前缀名称的约定与原版全部相同；但 `_Lbound@_Tree<map<string>>` 变成 80 字节（原版 138），说明原版 GL 集合不同 |
| `gl_split.py MODULE [OUT]` | 一个 `/GL` 组里哪些函数依赖同组其它文件的内联：每个文件单独 `/GL /c` 后 `link /LTCG /OPT:NOREF /LTCGOUT`，与组的原生对象按 COMDAT 比较 | `text` 组：173 个组函数里 45 个无单独副本能复现（`basic_string` 实例、`CFont` 成员），私有调用约定的选择随可见性变化；`/INCLUDE:` 会让 LTCG 保留公开约定，故不能用 |
| `fold_bytes.py [MAP] [--all]` | 同时报出不同原址被合并和同一原址被拆分的情况 | 第 9 轮复核，合并 68 → 35 组，拆分 10 → 28 处。原始字节和目标相同 18 → 4 组，仅相对位移不同 24 → 10 组 |
| `run41.sh`、`run41b.sh`、`run41c.sh` | ICF 对 `/LTCGOUT` 原生对象、`.lib` 成员、两个原生对象是否一视同仁 | 普通对象全部折叠；原生对象的副本因 LTCG 代码生成改变（116/119/122 字节）不折叠，字节相同的原生对象之间折叠，`.lib` 成员与普通对象无差别 |
| `run42.sh`–`run42d.sh` | 哪个选项让 GL 派生函数成为 ICF 孤岛 | `/LTCG` 链接带 `/DEBUG` 且 `/GL` 对象带 `/Z7` 或 `/Zi` 时，GL 派生函数不与普通对象折叠，GL 之间仍折叠，funclet/handler 跨类折叠；去掉 `/DEBUG` 或 GL 对象的调试信息即恢复折叠；只有普通对象时 `/DEBUG` 无影响 |
| `run43.py` | 候选的两步流程是否同样产生孤岛 | framework 的 45 个 `/GL` 对象加 `/Z7` 后原生对象 1,611 个 COMDAT 逐字节不变；该原生对象与 `reimu.obj` 在 `/DEBUG` 下不再折叠 `_Tidy@list<unsigned>`、`_Ufill`、`_Xran`，不带 `/DEBUG` 时折叠，不加 `/Z7` 时照旧折叠 |

证据文件在 `build/evidence/round7/`：`run40.out`、`run40b.out`、`split_plan_420000_7e0000.txt`、
`split_plan.json`、`select_v1.out`、`select_v2.out`、`select_v3.out`、`select_v*.order.txt`、
`select_v2.align.txt`、`select_block.txt`、`select_v*.spec`。

选择画面块 `0x4215a0–0x425ce0` 的三份 spec：v1 只含登记的外部定义与 `template class CEffectManager<CSelectObject>;`；
v2 在末尾、v3 在 `Detach` 之后加入一段无人引用、使用 `vector<FrameData>::assign/push_back/insert` 的函数。
三份都用 effects 模块标志编译，所有登记名称与候选对象逐字节相同；v1 输出 57/98 个块内名称，v2/v3 输出 75/98 个且次序逐行相同。

第 8 轮证据：`block_pilot.json`、`block_pilot_full.log`、`boundaries2_420000_7e0000.txt`、`segments2_420000_7e0000.json`、
`fold_bytes.txt`、`fold_bytes_z7.txt`、`run41.out`、`run41b.out`、`run41c.out`、`run42.out`、`run42b.out`、`run42c.out`、`run42d.out`、`run43.out`。
`run42*.sh` 带 `/DEBUG` 的链接在 CI 镜像里会留下 `mspdbsrv.exe`，脚本末尾用 `pkill -9 -x mspdbsrv.exe` 收尾。
第 9 轮复测使用 `build/evidence/round9/`。按 run42、run42b、run42c、run42d 的顺序执行。run42 会生成后续所需的三个 /Z7 对象，g11 和 g12 显式使用带 /GL /Zi 的输入。run43 依赖 `make compile` 生成的普通对象，并独立重编两套原生对象，避免当前默认 /Z7 污染对照组。
`text_duplicates.check_references` 只接受实测的可丢弃 .debug$F 记录和 .debug$S 成对引用。

`fold_bytes.py` 从两侧可唯一定位的名称出发，按原版地址取长度，比较解码后的操作数字段。IDENTICAL 表示原始字节与目标都一致，RELATIVE 表示只有相对位移不同，TARGET 表示目标不同，CHAIN 表示目标不同但已知长度的完整目标体相同。UNDECODED 和 NOSIZE 分别标记未完整解码和缺少唯一长度。多个副本存在不同情况时组合标签。分类仅用于分析，不改变整文件或函数匹配结果。
