# 第 5 轮实验脚本

这些脚本记录第 5 轮编译与链接实验。全部在 CI 镜像内运行：
`./ci bash tools/experiments/round5/<脚本>.sh`，或在 `./ci python3 tools/experiments/round5/<脚本>.py …`。
链接实验把工作文件写到 `build/exp_r3/`，每次运行都重新编译，输出只打印到标准输出。

| 脚本 | 问题 | 结论 |
| --- | --- | --- |
| `run26.sh` | RTM 编译的对象能否与 SP1 编译的对象折叠 | 字节与重定位相同时折叠 |
| `run27.sh` | `/O2 /Gy-` 是否仍生成函数 COMDAT；对象节的形态 | 仍生成；`.text` COMDAT 属性 `0x60501020`，带关联的 `.debug$F` |
| `run28.sh` | `/LTCG` 是否改写单个对象内的函数次序 | 改写；原版前缀区的字符串函数次序与 LTCG 一致 |
| `run29.sh` | `/LTCGOUT` 原生 COMDAT 是否含节尾填充 | 不含 |
| `run30.sh` | 手工构造的两个相同函数 COMDAT，哪种属性差异阻止 `/OPT:ICF` 折叠 | 节对齐、节属性、节名组、大小、多一条重定位阻止；选择类型、符号类型、`.debug$F`、标号不阻止 |
| `run31.sh` | 多层调用链是否收敛折叠 | 三种对象次序下每层都折叠 |
| `run32.sh` | 重定位目标是同名重复 COMDAT（内联辅助函数、各对象自带的字面量）时是否折叠 | 折叠 |
| `mkcoff.py` | 生成只有一个函数 COMDAT 的 i386 COFF 对象 | `run30.sh` 使用 |
| `coffsec.py` | 列出 COFF 节的 COMDAT 选择、对齐与符号 | `--symbols` 时只列 `.text` |
| `alignscan.py` | 统计目录内所有对象 `.text` COMDAT 的对齐 | 候选 762 个对象、126,518 个 COMDAT 全为 16 字节 |
| `libcompids.py` | 列出 COFF 归档每个成员的 `@comp.id`（`prodid<<16 \| build`） | `-v` 列出 RTM 与无编号成员；PlatformSDK 导入库的长格式成员为 `0x5d/4035` |
| `esi_scan.py` | 原版映像中先读 ESI 的已登记函数（LTCG 私有约定） | `--runs` 按 64 KiB 窗口统计；46/60 落在 `0x401000–0x41ffff` |
| `esi_scan_map.py` | 按候选 MAP 自身地址做同样的扫描 | 用于对照 |
| `origwalk.py` | 沿原版地址顺序列出地址簿名称与候选提供对象 | `--runs` 合并连续同提供者的区段，`--from/--to` 限定范围 |
| `dr.py` | 反汇编映像的若干区间 | `dr.py <exe> <va> <size> …` |
| `near.py` | 列出原版某个地址附近的地址簿条目及候选提供者 | `near.py <map> <va> [半径]` |

手工对象的发现修正了第 4 轮“不同节对齐不阻止折叠”的记录：`run30.sh` 的 v02/v19/v20 显示
`ALIGN_1`、`ALIGN_8`、`ALIGN_32` 的副本都不与 `ALIGN_16` 的副本折叠。
