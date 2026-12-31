# 持续集成与逐字节核验

[CI](https://github.com/AgentMystia/th123/actions/workflows/ci.yml) 先检查工具和仓库内第三方源码，再编译 x86 对象、核对重定位后的内容、检查 LINK 映射表并运行行为测试。作业摘要会标明本次是否直接读取了原版 EXE。

## Windows x86 开发版

运行 `make preview`。它先执行与 `make check-records SDK=1` 相同的检查，再用一份独立的 VC8 响应文件链接开发版。诊断映像仍在临时目录中核验后删除，开发版链接不允许未解析的符号。启动入口来自 `win_main.obj`，按原版顺序排列全局初始化对象，用自绘图标和仓库内的清单编译资源。

构建只为开发版重新编译带 `TH123_PREVIEW` 的 [WinMain](../src/framework/win_main.cpp) 并加入[开发版入口辅助代码](../preview/launch.cpp)。所有资源包与转换文本入口均直接链接自真实游戏对象，不再需要占位桩。将原版 `th123a.dat` / `th123b.dat` / `th123c.dat` 放到同目录即可直接启动游玩，`--loose` 仍可读取独立目录中的普通文件。上述开发版入口辅助代码不计入匹配统计。

构建脚本检查 PE32 类型、入口与资源，再用 Wine 在空目录中执行 `th123.exe --self-test`，检查全局初始化、随机数、三角函数以及合成 DAT 归档与 `.cv0`/`.cv1` 转换文本读取。只有进程正常结束、输出明确的通过标记且没有崩溃报告，才会把程序写入 `build/sp1/preview/`。CI 在行为测试和校验和检查通过后上传 `th123-preview-win32`，其中仅有程序、说明和 `SHA256SUMS`。构建页摘要提供下载链接。开发版和未来的整文件验收候选保存在不同路径。

## 首页进度图

`make progress` 同步更新两套 SVG。只重绘时运行 `make progress-chart`，脚本先核对 `docs/progress.md` 与已提交摘要，再分别用游戏函数和全部代码的字节数计算进度条宽度。CI 通过 `make check-progress-chart` 检查两张图。共用入口、数据记录和未完成的函数不会重复增加覆盖率。

## 没有原版文件时

在已配好工具链的工作区运行 `make check-records`。它会编译当前源码，读取 [已核验记录的摘要](../config/verified.json)，对每个登记项解析完整的重定位。每个模块的 SHA-256 绑定了修饰名、类型、入口地址、区间起点、长度、重定位数和完整字节的 SHA-256。共享同一地址的各个名称都参与核对。缺失定义、冲突副本、无法解析的重定位、长度变化或模块摘要不同都会使检查失败。

快照还保存目标 EXE 和[进度表](progress.md)的 SHA-256，以及具名导入槽地址。比较工具用这些地址解析导入引用，并核对从 SDK 重新排列的各个 IAT 槽。这个文件不含原版代码，也不参与编译或链接。LINK 映射表的来源检查与 `make check-link` 共用同一套逻辑。

`make check-records` 会核对同一次 `make progress` 生成的进度表。遗漏更新进度表或手动更改百分比都会使检查失败。x86 测试通过后，GitHub Actions 在任务摘要中显示进度表，链接指向该次构建的提交。缺少原版文件时，摘要会说明覆盖率来自快照。

`python3 tools/import_layout.py --snapshot` 从 10 个 SDK 导入库重建[四个导入区间](imports.md#从-sdk-重建导入区间)，核对各自的摘要。按序号导入的 14 个 Winsock 入口另行检查 COFF 名称与编号。

CI 用同一批对象和快照先运行 `make check-records SDK=0`，再通过 `make preview` 运行 SDK 核验与开发版自检。两次分别检查默认链接与加入 SDK 输入后的链接。VC8 折叠的私有函数可能分别来自不同的运行库成员，两次检查都按[对应的配置](../project.toml)核实提供者和地址。加入 SDK 时还从[实际的 VC8 链接映像](imports.md#直接链接-sdk)核对 10 个 DLL、171 个导入项及两段 DirectX 数据。缺少原版时以 SDK 和快照重建的导入表为比较基准。没有完整 SDK 的本地工作区仍可单独运行默认的 `make check-records` 或 `make check-link`。

快照检查能发现构建结果相对已核验版本的变化。它依赖仓库内快照的可信度，不能独立证明快照来自原版。涉及快照变更的评审应结合原版复核。

公开环境用 `python3 tools/check_directx.py --snapshot` 从固定的 x86 SDK 库还原 [DirectX 静态数据](imports.md#directx-静态数据)，分别检查两个区间的长度和 SHA-256。

公开环境还会用 `make test-resources` 编译一幅合成图标与应用清单。实际图标和完整[资源段](resources.md)在有私有输入时单独核验。

## 有原版文件时

使用 [项目环境](../README.md#在现有工作区复现) 的原始文件和工具链。变更源码、登记项或链接来源后，依次执行以下命令。

```sh
make check
make progress
make check-records
make check-records SDK=1
make check-resources
make check-directx
make test-retail
```

`make progress` 会重新读取固定指纹的 EXE 和当前对象。只有完整比较通过、报告和当前输入相符后，才会写入 [进度表](progress.md) 与快照。两份文件和对应进度图随变更一起提交。请勿根据未通过的构建手动填写摘要。

配置了 `TH123_ORIGINAL_EXE_URL` 的受信任 GitHub Actions 环境还会核对下载文件的 SHA-256，执行 `make match`、`make check-link SDK=1`、`make check-resources`、`make check-imports`、`make check-directx` 和 `make progress`，检查已提交的进度表、记录摘要与两张图是否仍可复现。请勿将原版文件、私有下载地址或访问凭据提交到仓库。

上述检查覆盖已登记的完整区间。最终交付仍须由 `make check-exe` 对比实际链接产物与原版文件的全部字节。
