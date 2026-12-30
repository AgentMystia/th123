# 持续集成与逐字节核验

[CI](https://github.com/AgentMystia/th123/actions/workflows/ci.yml) 先检查工具和仓库内第三方源码，再编译 x86 对象、核对重定位后的内容、检查 LINK 映射表并运行行为测试。作业摘要会标明本次是否直接读取了原版 EXE。

## 没有原版文件时

在已配好工具链的工作区运行 `make check-records`。它会编译当前源码，读取 [已核验记录的摘要](../config/verified.json)，对每个登记项解析完整的重定位。每个模块的 SHA-256 绑定了修饰名、类型、入口地址、区间起点、长度、重定位数和完整字节的 SHA-256。共享同一地址的各个名称都参与核对。缺失定义、冲突副本、无法解析的重定位、长度变化或模块摘要不同都会使检查失败。

快照还保存目标 EXE 和[进度表](progress.md)的 SHA-256，以及具名导入槽地址。比较工具用这些地址解析导入引用，并核对从 SDK 重新排列的各个 IAT 槽。这个文件不含原版代码，也不参与编译或链接。LINK 映射表的来源检查与 `make check-link` 共用同一套逻辑。

`make check-records` 会核对同一次 `make progress` 生成的进度表。遗漏更新进度表或手动更改百分比都会使检查失败。x86 测试通过后，GitHub Actions 在任务摘要中显示进度表，链接指向该次构建的提交。缺少原版文件时，摘要会说明覆盖率来自快照。

`python3 tools/import_layout.py --snapshot` 从 10 个 SDK 导入库重建[四个导入区间](imports.md#从-sdk-重建导入区间)，核对各自的摘要。按序号导入的 14 个 Winsock 入口另行检查 COFF 名称与编号。

CI 用同一批对象和快照先运行 `make check-records SDK=0`，再运行 `make check-records SDK=1`。两次分别检查默认链接与加入 SDK 输入后的链接。VC8 折叠的私有函数可能分别来自不同的运行库成员，两次检查都按[对应的配置](../project.toml)核实提供者和地址。加入 SDK 时还从[实际的 VC8 链接映像](imports.md#直接链接-sdk)核对 10 个 DLL、171 个导入项及两段 DirectX 数据。缺少原版时以 SDK 和快照重建的导入表为比较基准。没有完整 SDK 的本地工作区仍可单独运行默认的 `make check-records` 或 `make check-link`。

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

`make progress` 会重新读取固定指纹的 EXE 和当前对象。只有完整比较通过、报告和当前输入相符后，才会写入 [进度表](progress.md) 与快照。两份文件随变更一起提交。请勿根据未通过的构建手动填写摘要。

配置了 `TH123_ORIGINAL_EXE_URL` 的受信任 GitHub Actions 环境还会核对下载文件的 SHA-256，执行 `make match`、`make check-link SDK=1`、`make check-resources`、`make check-imports`、`make check-directx` 和 `make progress`，检查两份已提交文件是否仍可复现。请勿将原版文件、私有下载地址或访问凭据提交到仓库。

上述检查覆盖已登记的完整区间。最终交付仍须由 `make check-exe` 对比实际链接产物与原版文件的全部字节。
