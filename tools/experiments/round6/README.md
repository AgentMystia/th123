# 第 6 轮实验脚本

记录第 6 轮编译单元和折叠实验。全部在 CI 镜像内运行：
`./ci bash tools/experiments/round6/<脚本>.sh`，或 `./ci python3 tools/experiments/round6/<脚本>.py …`。
链接实验把工作文件写到 `build/exp_r3/icf13`、`icf14`、`order1`，输出只打印到标准输出。

| 脚本 | 问题 | 结论 |
| --- | --- | --- |
| `run33.sh` | `/GL` 对象经 `/LTCG` 生成的 `list<int>`/`vector<int>` 辅助函数能否与普通 `/O2` 对象的相同函数折叠 | GL 内部调用约定改为 ESI 入口、跳板变为 10 字节，与普通代码字节不同，不折叠；两份都是 GL 或都是普通对象时按名去重并折叠 |
| `run34.sh` | `/LTCGOUT` 原生 COMDAT 与普通对象 COMDAT 的属性、选择、大小、重定位、`.debug$F` | 属性、选择、对齐相同；GL 版 `_Tidy@list<int>` 71 字节 ESI 入口，普通版 72 字节 `push esi; mov esi, ecx` |
| `run35.sh` | ICF 是否有函数大小或重定位数上限 | 21–532 字节、1–32 条重定位的相同副本全部折叠 |
| `run37.sh` | VC8 单元内函数输出次序的规则 | 头文件内联函数按声明顺序在前；非模板外部定义按源码顺序；引用未实例化模板的函数推迟，实例按首次需要顺序输出，推迟的函数在闭包完成后输出 |
| `comdat_order.py` | 按节序列出对象 `.text` COMDAT 的首个外部符号 | `--all` 列出节内全部符号 |
| `tu_infer.py` | 沿原版地址顺序统计候选提供者 | `--runs` 提供者区段；`--clusters` 交替对象聚类；`--objects` 每个对象 COMDAT 次序对原版地址的逆序比例；`--segments` 提供者连贯块；`--object NAME` 列出某对象的函数与原版地址 |
| `unity_pilot.py` | 把若干候选文件合成一个单元编译，比较字节与次序 | `--variant=名=a.cpp,b.cpp`；合并会让跨文件定义被内联，改变函数字节 |

证据文件在 `build/evidence/round6/`：`run33.out`、`run34.out`、`run35.out`、`run37.out`、
`object_order.txt`、`segments_420000_490000.txt`、`unity_pilot_v2.txt`。

| `run38.sh` | 关联 `.debug$F` 记录的内容是否参与 ICF 比较 | 不参与；内容任意（含 LTCG 写法）都折叠，`mkcoff.py --debugf HEX` 指定记录 |

`tu_infer.py --blocks 12 --from 0x401000 --to 0x7e0000 --json …` 把整个游戏区切成 358 个连贯块并写出
每个名称的提供者与定义对象数；`--boundaries` 按输出次序模型列出单元边界候选（有误报，见 PLAN 第 2.4 节）。

| `trial.py` | 把某个原版地址对应的候选对象代码重定位后与原版逐字节比较，并反汇编首差附近 | `trial.py VA SIZE [--object OBJ]`；`--object` 指定实验对象，默认按当前 `build/sp1` 查找提供者 |
| `run39.sh` | `/ORDER` 同时列出两份相同 COMDAT 时是否仍折叠 | 仍折叠；`/OPT:NOREF` 亦然 |

`CTextureManager::Bind`（`0x405190`）的 13 种写法、3 个 `/GL` 组和 16 种编译选项试验记录在
`build/evidence/round6/bind_*.txt`，均未产生原版的空栈槽。

| `fold_align.py` | 候选每个折叠组的名称在原版落在几个地址，未折叠副本的对齐有无规律 | 68 组有 2–4 份原版副本；76 个在 32 字节边界、58 个只在 16 字节边界，无规律 |
| `rtmlink.py` | 用 RTM `link.exe` 以相同输入链接，折叠组是否不同 | 701 组、地址与 SP1 相同；`--baseline MAP` 比较两份 MAP |

冷构建：`tools/cold_build.sh HEAD build/repro/r6-cold1` 对 `fc68af8` 得到 A、B 与主候选三者相同的 `691f1325…`。
