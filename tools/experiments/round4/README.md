# 第 4 轮实验脚本

从第 3、4 轮的临时目录 `build/exp_r3/` 原样保存。
在 CI 镜像内运行：`./ci bash tools/experiments/round4/<脚本>.sh`；`ltcglink.py` 以
`PYTHONPATH=tools ./ci python3 tools/experiments/round4/ltcglink.py <输出目录> [--no-order]` 运行。
脚本把工作文件写到 `build/exp_r3/`，依赖当时的候选对象与 `/ORDER` 文件。

| 脚本 | 问题 | 结论 |
| --- | --- | --- |
| `run18.sh`、`run19.sh`、`run20.sh` | `/ORDER` 与 ICF 折叠组的关系 | 折叠组的位置由被折叠别名的 `/ORDER` 条目决定，保留拷贝的条目被忽略 |
| `run21.sh` | 各对象自带相同字面量、`/Z7`、`/Zi`、`/LTCG` 下是否折叠 | 字面量折叠；其余见 PLAN |
| `run22.sh` | 调用方在相同辅助函数之前定义时是否折叠 | 四个调用方全部折叠 |
| `run23.sh` | 带 EH funclet 的函数在 GL、`/DEBUG` 下是否折叠 | 非 GL 之间折叠；GL 与非 GL 之间因栈偏移不同不折叠 |
| `run24.sh` | `/DEBUG` 下不同文件、不同行的相同函数是否折叠 | 折叠 |
| `run25.sh` | `/Z7` 加 `/DEBUG` 是否折叠 | 折叠 |
| `foldcmp.py` | 候选每个折叠组在原版中的副本数 | 71 组原版保留更多副本，约 `0x20a1` 字节 |
| `maskcmp.py` | 掩码时间相关头部字段后比较两个 PE | 两次候选相同 |
| `ltcglink.py` | 73 个 `/GL` 对象交给真正的 `/LTCG` 链接 | 可链接；Rich `0x0072` 计 73；折叠集合仍与原版不同 |
| `coffsyms.py`、`dups.py`、`findcopies.py`、`mapdump.py`、`dump.py`、`region.py`、`pdbtool.py` | 列出归档成员符号、重复函数、MAP 反汇编、区间等辅助脚本 | — |
