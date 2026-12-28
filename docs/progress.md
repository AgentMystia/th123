# 逐字节核验进度

目标为 1.10a (Japanese)，使用 VC 14.00.50727.762。运行 `make progress` 可更新此表。
分母只包含已登记的完整函数。游戏函数总数仍待核实，不能据此计算整作完成率。

| 模块 | 通过的游戏函数 | 通过的字节 |
| --- | ---: | ---: |
| [`background`](../config/background.csv) | 52 | 31,857 |
| [`battle`](../config/battle.csv) | 321 | 130,083 |
| [`core`](../config/core.csv) | 27 | 1,953 |
| [`effects`](../config/effects.csv) | 12 | 26,251 |
| [`fighters`](../config/fighters.csv) | 269 | 59,654 |
| [`framework`](../config/framework.csv) | 57 | 10,949 |
| [`game`](../config/game.csv) | 147 | 34,707 |
| [`graphics`](../config/graphics.csv) | 98 | 12,587 |
| [`input`](../config/input.csv) | 261 | 88,825 |
| [`io`](../config/io.csv) | 33 | 6,489 |
| [`replay`](../config/replay.csv) | 22 | 7,588 |
| [`script`](../config/script.csv) | 28 | 5,537 |
| [`sound`](../config/sound.csv) | 52 | 7,034 |
| [`startup`](../config/startup.csv) | 7 | 1,270 |
| [`text`](../config/text.csv) | 6 | 1,061 |
| [`texture`](../config/texture.csv) | 11 | 2,446 |
| **合计** | **1,403** | **428,291** |

按首地址去重。多个名称共用同一段代码时，表中只归入首个登记模块。
以下内容独立核验，均不计入游戏函数的数量和字节数。

| 类别 | 通过的项数 | 通过的字节 |
| --- | ---: | ---: |
| 库函数 | 428 | 66,410 |
| 编译器生成函数 | 342 | 15,300 |
| 异常处理代码段 | 301 | 19,880 |
| 异常展开表 | 301 | 19,628 |
| 虚表（含前置指针） | 279 | 10,260 |
| RTTI | 1,364 | 32,771 |
| 常量与字符串 | 684 | 10,577 |

去重后核对了 28,011 处重定位，无掩码。另有 676 个符号仅用于提供地址。
各符号的候选对象、重定位数、首个差异和编译参数见 `build/match-sp1.json`。
整份 EXE 仍待重建和核对。复现方法见[匹配流程](matching.md)。
