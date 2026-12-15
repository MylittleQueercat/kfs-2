# KFS-2 · GDT & Stack

开局 32 位，一块 VGA 文本屏，一个会闪的光标。这关的主线是把全局描述符表（GDT）放到物理地址 `0x800`，让 CPU 用上它，再看看内核栈里到底压了什么。

## 直接开机

仓库自带启动镜像，有 QEMU 就能玩。

```sh
qemu-system-i386 -cdrom kfs2.iso
```

想自己编译，准备支持 32 位 x86 的 GCC、GNU Make、NASM、GNU ld 和 QEMU，然后在仓库根目录运行 `make run`。要重新打包 GRUB 镜像，用 `make iso`，本地打包需要 GRUB 的 i386-pc 模块和 xorriso，也可以走 Makefile 里的 Podman 路径。

## 第一次进 shell

先敲 `gdt`。看到 `0x800` 和 `56 bytes` 就对了：第 0 项留空，后面是内核态和用户态各自的代码段、数据段、栈段。七项，每项八字节。接着敲 `stack`，左边是栈地址，右边是那里存的 32 位值，从当前 ESP 往栈顶看，最多十六行。

| 命令 | 效果 |
| --- | --- |
| `help` | 列出命令 |
| `gdt` | 显示 GDT 的地址和大小 |
| `stack` | 查看当前内核栈 |
| `echo GG` | 给自己回一句 GG |
| `clear` | 清屏 |
| `reboot` | 重启，再来一局 |
| `halt` | 在默认 QEMU 配置下关机收工 |

想顺着源码走一遍？从启动入口进，看 GDT 怎么装进 GDTR，再看 shell 怎么把栈打印到屏幕上。[启动汇编](boot/boot.asm) · [GDT 实现](src/gdt.c) · [内核与 shell](src/kernel.c) · [题目原文](kfs-2.pdf)
