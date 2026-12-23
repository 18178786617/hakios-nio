<!-- Made by tools/docs-gen.py from devices/*/device.conf and socs/*/soc.conf. Do not edit: change that, then run tools/docs-gen.py. -->


# Devices

Every device with a repository, and how far each part of it works. A device of yours: [Port a device](../porting/index.md).

| Device | SoC | display | touch | buttons | cpu | gpu | storage | audio | battery | haptic | camera | torch | wifi | bluetooth | cellular | network | thermal | usb | sensors |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| [MOTO Edge S (XT2125-4)](nio.md) | `sm8250` | partly | partly | partly | partly | partly | partly | no | partly | no | no | no | no | no | no | no | partly | no | no |
| [QEMU virt (aarch64)](qemu.md) | `none` | yes | yes | yes |  | no | yes | yes |  |  |  |  |  |  |  | yes |  |  |  |
| [Xiaomi Mi 10S](thyme.md) | `sm8250` | partly | partly | partly | yes | yes | partly | partly | partly | partly | partly | yes | yes | partly | no | partly | yes | partly | no |

An empty cell is a part nobody has looked at on that device yet.

## SoC families

| SoC | What | |
|---|---|---|
| `sm8250` | Qualcomm SM8250 (Snapdragon 865/870) | carried by nio, thyme (`devices/nio/soc/`) |
