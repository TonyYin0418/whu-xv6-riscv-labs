# WHU xv6-riscv Labs

武汉大学计算机学院 2026–2027 学年第一学期操作系统实验记录，面向 2024 级雷军班。课程以 MIT PDOS 的 [xv6-riscv](https://github.com/mit-pdos/xv6-riscv) 教学内核为基础，包含希冀平台功能扩展和 xv6 九阶段裁剪与拼接。实验要求见[课程设计任务书](课程设计任务书.pdf)。

## 希冀平台实验

Lab1–Lab2 涵盖基础用户工具与系统调用。Lab3–Lab10 各有独立分支，包含实现和实验说明。切换到对应分支启动 xv6，再在 xv6 shell 中运行下列测试。

| 分支 | 实验主题 | 本地测试入口 |
| --- | --- | --- |
| [`lab3`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab3) | 伙伴分配器、动态文件表与惰性页分配 | `alloctest`、`lazytests` |
| [`lab4`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab4) | 写时拷贝 `fork` | `cowtest` |
| [`lab5`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab5) | 大文件与符号链接 | `bigfile`、`symlinktest`、`usertests` |
| [`lab6`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab6) | 文件内存映射与共享写回 | `mmaptest`、`usertests` |
| [`lab7`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab7) | 每 CPU 空闲页链表与分桶块缓存 | `kalloctest`、`bcachetest`、`usertests` |
| [`lab8`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab8) | E1000 驱动与 UDP 套接字 | 宿主机运行 `make server`（需 Python 2），xv6 中运行 `nettests` |
| [`lab9`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab9) | 简易 shell `nsh` | `testsh nsh` |
| [`lab10`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/lab10) | 用户态线程与定时闹钟 | `uthread`、`alarmtest`、`usertests` |

## xv6 裁剪与拼接

[`splice`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/splice) 分支从最小启动内核逐步恢复到交互式 shell。每个标签都可独立构建并启动，早期阶段通过串口输出观察相应功能。

| 标签 | 实现与验证 |
| --- | --- |
| [`stage1`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage1) | 进入 S 模式，观察三核启动提示 |
| [`stage2`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage2) | 恢复物理页分配与 Sv39 内核页表，观察分页启用后的启动输出 |
| [`stage3`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage3) | 接入 Sstc 定时器和 PLIC 串口中断，观察定时输出及串口输入响应 |
| [`stage4`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage4) | 恢复跳板页并进入首个用户进程，观察用户态调用输出 |
| [`stage5`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage5) | 接入系统调用分发与用户堆管理，观察 `sbrk()` 堆顶变化 |
| [`stage6`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage6) | 恢复多进程抢占调度与异步串口输出，观察子进程运行与回收 |
| [`stage7`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage7) | 接入 VirtIO 和块缓存，核对超级块与盘块读写结果 |
| [`stage8`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage8) | 恢复日志事务、inode 和 `exec()`，观察磁盘程序装载与运行 |
| [`stage9`](https://github.com/TonyYin0418/whu-xv6-riscv-labs/tree/stage9) | 恢复控制台和交互式 `sh`，可运行 `execchild2`、`test`、`cd .` |

## 安装、构建与运行

在 Apple Silicon macOS 上安装 QEMU、RISC-V 交叉编译器及 Binutils。

```sh
brew install qemu riscv64-elf-gcc riscv64-elf-binutils
```

Ubuntu 可安装以下依赖。

```sh
sudo apt install build-essential gcc-riscv64-linux-gnu binutils-riscv64-linux-gnu qemu-system-misc bc
```

克隆仓库后选择一个实验分支或阶段标签，切换后清理旧构建文件。

```sh
git clone https://github.com/TonyYin0418/whu-xv6-riscv-labs.git
cd whu-xv6-riscv-labs
git switch --track origin/lab10
make clean
make qemu CPUS=3
```

验证裁剪阶段时，可单独检出任一阶段标签。对会写入磁盘的阶段，可用 QEMU 的 `-snapshot` 选项保留初始磁盘镜像。

```sh
git switch --detach stage9
make clean
make qemu CPUS=3 QEMU='qemu-system-riscv64 -snapshot'
```

退出 QEMU 时先按 `Ctrl-A`，再按 `X`。本地测试用于开发与复现，课程实验的提交和评分以希冀平台为准。

## 实验报告

[报告目录](report/)包含[签名版 PDF](report/2024302131025-尹玉文东.pdf)、[可编辑的 Word 报告](report/2024302131025-尹玉文东.docx)、[报告书写规范](report/操作系统实验报告书写规范.doc)和[封面模板](report/操作系统实验报告封面.docx)。报告记录了构建环境、实验设计、关键代码与 QEMU 验证结果。
