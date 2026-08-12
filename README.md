# xbox_c8t6

STM32F103C8T6（HAL 库 + CubeMX）实现的 **Xbox 360 手柄（CustomHID）模拟器**。

## 工程说明

- 平台：STM32F103C8T6，HSE 8MHz → PLL ×9 → 72MHz → USB 48MHz
- 外设：USB Device（Custom HID），GPIOC Pin13（LED）
- 枚举信息：VID = 0x045E（Microsoft），PID = 0x028E（Xbox 360），bMaxPacketSize0 = 8
- 配置描述符：Xbox 360 原版 153 字节原始数据

## 重要：CubeMX 重新生成后必须恢复的文件

每次用 CubeMX 重新生成工程，以下 5 个文件会被覆盖回 ST 默认值，**必须从 git 恢复**：

| 文件 | 修改内容 |
|---|---|
| `USB_DEVICE/App/usbd_desc.c` | 设备描述符（bDeviceClass=0xFF、bMaxPacketSize0=0x08、bcdDevice=0x0114）、VID/PID/厂商/产品名 |
| `USB_DEVICE/Target/usbd_conf.h` | `USBD_CUSTOMHID_OUTREPORT_BUF_SIZE` = 32 |
| `Middlewares/ST/STM32_USB_Device_Library/Class/CustomHID/Src/usbd_customhid.c` | CfgFSDesc 替换为 Xbox 360 的 153 字节原始配置描述符 |
| `Middlewares/ST/STM32_USB_Device_Library/Class/CustomHID/Inc/usbd_customhid.h` | 端点参数（EPIN/EPOUT = 0x20、EPOUT_ADDR = 0x02、CONFIG_DESC_SIZ = 153） |
| `Middlewares/ST/STM32_USB_Device_Library/Core/Inc/usbd_def.h` | `USB_MAX_EP0_SIZE` = 8（解决"设备描述符请求失败"的关键） |

### 恢复命令

重新生成后，在工程根目录执行：

```powershell
git checkout -- `
  USB_DEVICE/App/usbd_desc.c `
  USB_DEVICE/Target/usbd_conf.h `
  Middlewares/ST/STM32_USB_Device_Library/Class/CustomHID/Src/usbd_customhid.c `
  Middlewares/ST/STM32_USB_Device_Library/Class/CustomHID/Inc/usbd_customhid.h `
  Middlewares/ST/STM32_USB_Device_Library/Core/Inc/usbd_def.h
```

> 注意：VID/PID/厂商/产品名写在 `test.ioc` 里，重新生成后自动保留，无需恢复。

## 构建

- 打开 `MDK-ARM/test.uvprojx`（Keil）编译下载
