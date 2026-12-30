# Ogg 与 Vorbis

游戏通过[流读取回调](sound.md)为解码器提供字节流。库只依赖 C 运行时和回调接口。测试从位字段构造静音流，无需原曲、声卡或图形设备。

## 来源和复现

| 库 | 上游源码包 | 包的 SHA-256 | 收录文件及许可 |
| --- | --- | --- | --- |
| libogg 1.1.1 | [libogg-1.1.1.tar.gz](https://downloads.xiph.org/releases/ogg/libogg-1.1.1.tar.gz) | `269f8f6b11b8ac737cbd8ed8cfa244cc51ca42b6da6683336ba1413d2a00ceb3` | [ogg](../src/codec/ogg) · [COPYING](../src/codec/ogg/COPYING) |
| libvorbis 1.0.1 | [libvorbis-1.0.1.tar.gz](https://downloads.xiph.org/releases/vorbis/libvorbis-1.0.1.tar.gz) | `20b3cbdb4b05322d470404a7d2e8cdae1e0ce5372113218ae3cada3b29da70f7` | [vorbis](../src/codec/vorbis) · [COPYING](../src/codec/vorbis/COPYING) |

两者版权归 Xiph.org Foundation 所有。保留两份许可及各源文件中的版权说明。将 Ogg 的 `include/ogg/*.h` 与 `src/*.c` 放在同一目录，将 Vorbis 的 `include/vorbis/{codec,vorbisfile}.h` 和 `lib/*.{h,c}` 放在另一目录。省略独立程序 `barkmel.c`、`psytune.c`、`tone.c` 与编码器入口 `vorbisenc.c`。目录指纹见 [inputs.json](../config/inputs.json)。

保留上游换行、空格及算法，仅作下列源码调整。

- `lsp.c` 本来就用预处理指令包含 `lookup.c`。将被包含的文件改名为 `lookup.inc` 并更新两处引用，避免独立编译出重复的定义。
- 把 `mapping0.c` 的局部 `ilog` 及其调用改名为 `coupling_bits`，以区分不同对象里同名、长度不同的局部函数。
- [os.h](../src/codec/vorbis/os.h) 用 C 实现浮点转整数。对取值在整数范围内的有限采样和索引，按最近值取整，恰好一半时取偶数。原库的 x86 路径使用内联汇编。当前 C 实现没有改动浮点控制字。

## 构建与核验

原版 Rich Header 中的 `000a1fe8` 记录了 22 个构建号为 8168 的 C 对象。这与这里使用的 2 个 Ogg 和 20 个 Vorbis 编译单元数量相同。版本选择还以实际编译出的完整函数、常量与重定位核验。

[工具链准备脚本](../tools/ci/setup_toolchain.sh)按固定提交和包指纹准备 VC6 12.00.8168 的 C 前端、后端与头文件。只在 [codec 模块](../tools/codec_build.py)使用这套工具。它沿用项目的基础编译选项，使用独立的 `INCLUDE` 和 `WINEPATH`。游戏代码和最终链接仍使用 VC8。每个库对象的输入和编译器版本均记录在 `make report` 输出中。VC6 报告的 C4761 来自上游 `_fseek64_wrap` 将 64 位偏移传给 32 位 `fseek`，文件定位受该接口的范围限制。

```sh
make check-inputs
make report MODULES=codec
python tools/test_cpp.py --module codec --test codec_test --retail
```

[地址表](../config/codec.csv)收录了 205 个库函数符号，按地址去重后有 203 个函数，共 63,952 字节。另有 54 个数据项，共 27,144 字节。逐字节核验包含 1,199 处重定位。这些函数单列于库代码，不计入游戏函数覆盖率。

`ov_read`、`vorbis_coslook`、`vorbis_invsqlook` 和 `vorbis_fromdBlook` 的取整指令仍有差异，暂列为引用。[x86 测试](../tests/codec/codec_test.cpp)校验解码器结构布局，生成 8,192 Hz、1,024 帧的单声道和双声道流，检查带余数的短读、文件尾、时间和采样位置、跳转及回到开头。另用待输出缓冲区中的已知采样检查半整数取整、两端削波和声道交织。测试只覆盖构造的有效输入。
