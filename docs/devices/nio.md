<!-- Made by tools/docs-gen.py from devices/nio/device.conf. Do not edit: change that, then run tools/docs-gen.py. -->


# MOTO Edge S (XT2125-4) (`nio`)

| | |
|---|---|
| Vendor | Motorola |
| SoC | `sm8250` |
| Configuration | `make nio_defconfig` |
| Maintainer | nio-port |
| Repository | [`devices/nio/`](https://github.com/printlndarling/hakios-thyme/tree/main/devices/nio) |

## What works

| Part | State | |
|---|---|---|
| display | partly | Tianma 1080x2520 DSI video-mode + DSC LCD, 60/90 Hz; inherited GOP framebuffer at 0x9c000000; PM8150L WLED5 brightness sysctl written, not yet run on hardware |
| touch | partly | Novatek NT36672C on qupv3_se13 SPI @0xa94000, MODE_0, reset GPIO50, IRQ GPIO24; NT36672C protocol + TLMM GPIO bit-bang transport (SE13 GPIO36-39, dual TLMM base probe) written, not yet run on hardware |
| buttons | partly | Power and Vol- on PM8150 PON, Vol+ on PM8150 GPIO6 (same topology as thyme); hakios.nio_keys.c written, not yet run on hardware |
| cpu | partly | SM8250-AC (msm-id 0x164), 8 cores at 0,0x100..0x700; EPSS/RPMh cpufreq driver reused from thyme (same SoC), not yet run on hardware |
| gpu | partly | Adreno 650; pil_gpu_region@8681a000 (2 MiB) and a650_gmu.bin/a650_sqe.fw/a615,a620_zap.* surveyed on device; NIO_ADRENO driver adapted but disabled until fw-gpu/ is pulled and a real RAM boot verifies the zap path |
| battery | partly | PM8150B fuel gauge and PM8150 PON; HakiOS battery/charging not yet run on nio |
| storage | partly | UFS host @0x1d84000 on LUN4 (sde), 4096-byte logical blocks, A/B slots; 6 LUN layout needs dual-boot design |
| audio | no | awinic smart amp + kona-wcd9380 codec (differs from thyme CS35L41); ADSP port pending |
| haptic | no | AW8695 LRA (qti-haptics), differs from thyme AW8697 |
| camera | no | Motorola sensor stack (differs from thyme S5KHMX/S5K3T2); DT survey pending |
| torch | no | flash path not ported |
| wifi | no | QCA6390 expected on SM8250; firmware and board pairing not yet verified on nio |
| bluetooth | no | not ported |
| cellular | no | modem and telephony path not implemented |
| network | no | depends on Wi-Fi/cellular bring-up |
| thermal | partly | 27 TSENS inputs on SM8250; thermal governor reused from thyme with generic SM8250 limits (thyme-specific trips disabled), not yet run on hardware |
| usb | no | dwc3 gadget/USB-C path not ported |
| sensors | no | Moto CapSense / VL53L1 / SLPI sensor map not ported |

The state is what has been seen on this device, written down in `devices/nio/device.conf`; a part the table does not name has not been looked at.
