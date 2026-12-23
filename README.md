<div align="center">

# HakiOS — MOTO Edge S（`nio` / XT2125-4）

**在 MOTO Edge S（骁龙 870 / SM8250-AC）真机上运行开源 Darwin/XNU 内核与原生 iOS 16.5 用户态**

![Device](https://img.shields.io/badge/Device-MOTO%20Edge%20S%20(nio)-FF6900?style=flat-square)
![SoC](https://img.shields.io/badge/SoC-SM8250--AC%20(SD870)-3253DC?style=flat-square)
![Kernel](https://img.shields.io/badge/XNU-8796.121.2%20(iOS%2016.5)-000000?style=flat-square)
[![License](https://img.shields.io/badge/License-APSL--2.0%20%2F%20MIT-blue?style=flat-square)](LICENSE)

</div>

> **起步阶段**：本仓库以 [`printlndarling/hakios-thyme`](https://github.com/printlndarling/hakios-thyme)
> （小米 10S，同为 **SM8250-AC / kona / `msm-id 0x164`**）为基线，建立 MOTO Edge S（`nio`）的独立移植。
> `devices/nio/` 中的状态均来自真机 `XT2125-4` 的设备树与实测采集，**尚未在 nio 上完成 HakiOS RAM 引导**。
> 默认起步配置为 `CONFIG_FIRMWARE="none"`，零手机固件依赖；任何分区写入前请先备份。

## 1. 为什么以 thyme 为基线

- **SoC 完全相同**：CPU 八核布局 `0,0x100..0x700`、Adreno 650、UFS 控制器 `0x1d84000`、
  TLMM/kona 寄存器映射一致；`devices/nio/soc/` 直接复用 `sm8250` SoC 层。
- **thyme 已验证的硬件栈可作参照**：Adreno 650 OpenGL ES/Metal、QCA6390 Wi-Fi/BT、SDX55M 蜂窝、
  SLPI 传感器、UFS 持久化双启动与简中用户态已在该机跑通。

## 2. nio 与 thyme 的板级差异（主要工作量）

| 模块 | thyme（小米 10S） | nio（MOTO Edge S） |
|---|---|---|
| 触摸 | FocalTech FTS521，I2C，1079×2339 | **Novatek NT36672C，qupv3_se13 SPI @0xa94000 9.6 MHz MODE_0，reset GPIO50 / IRQ GPIO24，`EVENT_BUF=0x22D00`，1080×2520** |
| 显示 | 1080×2340 OLED，DSI command + DCS 0x51 | **1080×2520 天马 LCD，DSI video + DSC，60/90 Hz，GOP FB `0x9c000000`** |
| 按键 | PM8150 PON + PM8150 GPIO6 | PM8150 PON + TLMM GPIO（dtbo fragment 56/57） |
| 存储 | `boot_b` + `darwin` | **6 LUN，userdata 在 LUN4 `sde`，A/B 双槽** |
| 音频 / 震动 | CS35L41 / AW8697 | awinic + WCD9380 / AW8695 |
| 相机 / 传感器 | S5KHMX + S5K3T2 / SLPI 表 | Motorola sensor 与 CapSense / VL53L1 映射 |

详见 [`devices/nio/README.md`](devices/nio/README.md) 与 [`devices/nio/device.conf`](devices/nio/device.conf)。

## 3. 已落地

- `devices/nio/`：官方 `tools/hakios-device.py new nio --soc sm8250` 生成的完整设备层，含
  `device.conf`（18 项状态按真机证据填写，无虚报 `works`）、`configs/nio_defconfig`、
  `configs/nio.config`（`CONFIG_FIRMWARE="none"` 安全起步）、`soc/`、`metal.args`、`pull-firmware.sh`。
- `devices/nio/drivers/input/hakios.nio_touch.c` + `hakios.nio_spi.c`：NT36672C SPI 协议层
  （读写方向位、`set_page`、ID 握手 `0C ?? ?? 72 66 03`、66 字节报文解码、前两指 10 位压力）
  与 TLMM GPIO bit-bang 传输后端（SE13 GPIO36/37/38/39，MODE_0，双 TLMM 基址探测
  `0x0f100000` / `0x0f500000`，reset GPIO50 / IRQ GPIO24），`touchscreen=1` 门控；
  中断后端待接，当前用 10 ms 轮询。
- `devices/nio/drivers/display/hakios.nio_display.c`：继承 GOP framebuffer `0x9c000000`，
  通过 PM8150L WLED5（SID5 / PPID 0xd8 控制、0xd9 汇点，12-bit CABC 1）提供与 thyme 一致的
  `kern.hakios.brightness` sysctl（0..1000 permille），固件已配置的面板/DSC 不动。
- `devices/nio/drivers/input/hakios.nio_keys.c`：按 HakiOS 10S 的 PM8150 观察者通道读取方式实现
  电源/音量键（PON.0 电源、GPIO6.0 音量加、PON.1 音量减），`buttons=1` 门控；GPIO14 助手键待接。
- `devices/nio/drivers/power/hakios.nio_{board,cpufreq,thermal}.c`：同 SoC 复用 thyme 的
  `board_<block>=` 地址覆盖、EPSS/RPMh 调频与 TSENS 温控（禁用 thyme 专属温度 trip，走 SM8250 通用限值）。
- `devices/nio/ram.args`：与 `nio_defconfig` 对齐的 RAM 启动参数。
- `drivers/core/hakios.stubs.c`：两处条件扩展（`!defined(HAKIOS_NIO_TOUCH)` /
  `!defined(HAKIOS_NIO_KEYS)`），使 NIO 驱动接入公共 input core 的 hook。
- `Makefile` 默认 `DEVICE ?= nio`，`devices/manifest.conf` 注册 `device nio`。

## 4. 静态门禁

```sh
python3 tools/hakios-device.py check nio
python3 tools/hakios-config.py defconfig nio_defconfig
```

当前通过：`check nio` 全部通过；`nio_defconfig` 生成 80 字符 boot-arguments
（`cpus=7 bootcpu=7 ufs=2 touchscreen=1 battery_stop=25 battery_stop_poll=30 pmic=1`），
编译 `pmic battguard ufs nio_touch` 等设备驱动，固件需求 `none`。

## 5. 下一步（按顺序）

1. 真机验证 TLMM GPIO bit-bang 传输与 NT36672C 芯片 ID 握手，再接 GPIO24 中断后端替换 10 ms 轮询。
2. 建立 nio 的 Mu-Silicium UEFI 平台，验证继承 GOP framebuffer（`0x9c000000`）与最小 RAM 启动。
3. 接入按键、亮度、LUN4 UFS，再逐项启用 Adreno 650 / QCA6390 / 音频 / 震动 / 传感器。
4. **现阶段保持 Android + HakiOS 双系统**：按 nio 的 6 LUN 与 A/B 双槽设计，HakiOS 引导放 `boot_b`（LUN5），`darwin` 持久存储放 LUN4 `userdata` 尾部，详见 [`devices/nio/docs/dual-boot.md`](devices/nio/docs/dual-boot.md)；绝不写 `boot_a`、GPT 或 `userdata`，除非已完成备份与单独授权。以后可另行选择纯 HakiOS（不要 Android）模式，当前不启用。

## 6. 法律与致谢

- **开源协议**：XNU 补丁及派生代码遵循 [APSL 2.0](docs/LICENSE.APSL)，其余原创代码遵循 [MIT](LICENSE)。
- **上游仓库**：基于 [HakiOS](https://github.com/oosexgang/hakios-xnu-kernel) 与
  [`printlndarling/hakios-thyme`](https://github.com/printlndarling/hakios-thyme) 构建。
- **免责声明**：独立技术研究项目，**与 Apple 及 Motorola 无任何关联或背书关系**。
