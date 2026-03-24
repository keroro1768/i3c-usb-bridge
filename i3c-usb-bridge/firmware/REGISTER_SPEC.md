# STM32H5 USB 與 I3C 硬體控制暫存器規格

## 1. USB OTG 控制器 (USB_OTG_HS)

### 1.1 基本資訊

| 項目 | 說明 |
|------|------|
| 型號 | USB OTG HS (High Speed) |
| 速度 | 480 Mbps (High Speed) |
| 位置 | 0x40040000 |
| 時脈 | 48 MHz (HS) / 6 MHz (FS) |

### 1.2 重要暫存器

#### Core Global Registers

| 位址 | 名稱 | 說明 |
|------|------|------|
| 0x00 | GOTGCTL | OTG Control and Status |
| 0x04 | GOTGINT | OTG Interrupt |
| 0x08 | GAHBCFG | AHB Configuration |
| 0x0C | GUSBCFG | USB Configuration |
| 0x10 | GRSTCTL | Reset Control |
| 0x14 | GINTSTS | Interrupt Status |
| 0x18 | GINTMSK | Interrupt Mask |
| 0x1C | GRXSTSR | Receive Status Debug Read |
| 0x20 | GRXSTSP | Receive Status Read/Pop |
| 0x24 | GRXFSIZ | Receive FIFO Size |
| 0x28 | HNPTXFSIZ | Host Non-Periodic TX FIFO Size |
| 0x2C | HNPTXSTS | Host Non-Periodic TX FIFO Status |
| 0x40 | GCCFG | General Core Configuration |
| 0x44 | CID | Core ID |
| 0x58 | HPTXFSIZ | Host Periodic TX FIFO Size |
| 0x5C | DPTXFSIZ_1 | Device Periodic TX FIFO Size 1 |

#### Device Mode Registers

| 位址 | 名稱 | 說明 |
|------|------|------|
| 0x400 | DCFG | Device Configuration |
| 0x404 | DCTL | Device Control |
| 0x408 | DSTS | Device Status |
| 0x40C | DIEPMSK | Device IN Endpoint Mask |
| 0x410 | DOEPMSK | Device OUT Endpoint Mask |
| 0x418 | DAINT | Device All Endpoints Interrupt |
| 0x41C | DAINTMSK | Device All Endpoints Interrupt Mask |
| 0x444 | DVBUSDLY | Device VBUS Delay Timer |
| 0x448 | DVBUSPULSE | Device VBUS Pulse Control |

#### Endpoint Registers

| 位址 | 名稱 | 說明 |
|------|------|------|
| 0x500 + n×0x20 | DIEPCTL0-7 | Device IN Endpoint n Control |
| 0x900 + n×0x20 | DOEPCTL0-7 | Device OUT Endpoint n Control |
| 0x508 + n×0x20 | DIEPTSIZ0-7 | Device IN Endpoint n Transfer Size |
| 0x908 + n×0x20 | DOEPTSIZ0-7 | Device OUT Endpoint n Transfer Size |
| 0x50C + n×0x20 | DIEPINT0-7 | Device IN Endpoint n Interrupt |
| 0x90C + n×0x20 | DOEPINT0-7 | Device OUT Endpoint n Interrupt |

### 1.3 USB 腳位配置

| 腳位 | 功能 | 說明 |
|------|------|------|
| PA11 | USB_DM | USB D- |
| PA12 | USB_DP | USB D+ |
| PB13 | USB_VBUS | VBUS 偵測 (可選) |
| PB14 | USB_OTG_HS_DM | Alternate USB DM |
| PB15 | USB_OTG_HS_DP | Alternate USB DP |

### 1.4 USB 初始化序列

```c
// USB 時脈配置
__HAL_RCC_USB_OTG_HS_ULPI_CLK_ENABLE();
__HAL_RCC_USB_OTG_HS_CLK_ENABLE();

// USB 初始化
hUsbDevice.Instance = USB_OTG_HS;
hUsbDevice.Init.dev_endpoints = 4;
hUsbDevice.Init.speed = USB_SPEED_HIGH;
hUsbDevice.Init.dma_enable = ENABLE;
hUsbDevice.Init.phy_itface = USB_OTG_ULPI_PHY;
hUsbDevice.Init.Sof_enable = DISABLE;
hUsbDevice.Init.low_power_enable = DISABLE;
hUsbDevice.Init.vbus_sensing_enable = DISABLE;

HAL_USB_Device_Init(&hUsbDevice);
```

---

## 2. I3C 控制器

### 2.1 基本資訊

| 項目 | 說明 |
|------|------|
| 型號 | I3C (MIPI Compliant) |
| 速度 | up to 12.5 MHz (SDR) |
| 位置 | 0x4000A000 (I3C1) |
| 腳位 | SCL (PB6), SDA (PB7) |

### 2.2 重要暫存器

#### Control Registers

| 位址 | 名稱 | 說明 |
|------|------|------|
| 0x00 | I3C_CR | Control Register |
| 0x04 | I3C_CCR | Clock Control Register |
| 0x08 | I3C_CMDR | Command Descriptor Register |
| 0x0C | I3C_RXR | Receive Data Register |
| 0x10 | I3C_TXDR | Transmit Data Register |
| 0x14 | I3C_CMDDR | Command Data Register |
| 0x18 | I3C_CESR | Clear Error Status Register |
| 0x1C | I3C_IMR | Interrupt Mask Register |
| 0x20 | I3C_SR | Status Register |
| 0x24 | I3C_ICR | Interrupt Clear Register |
| 0x28 | I3C_PECR | PEC Register |
| 0x2C | I3C_TIMR | Timing Register |

#### Timing Registers

| 位址 | 名稱 | 說明 |
|------|------|------|
| 0x30 | I3C_TIMR0 | Timing Register 0 |
| 0x34 | I3C_TIMR1 | Timing Register 1 |
| 0x38 | I3C_TIMR2 | Timing Register 2 |
| 0x3C | I3C_TIMR3 | Timing Register 3 |

#### FIFO Registers

| 位址 | 名稱 | 說明 |
|------|------|------|
| 0x40 | I3C_RXFCR | RX FIFO Control Register |
| 0x44 | I3C_TXFCR | TX FIFO Control Register |
| 0x48 | I3C_RXFSTS | RX FIFO Status Register |
| 0x4C | I3C_TXFSTS | TX FIFO Status Register |

### 2.3 I3C 命令格式

#### Command Descriptor (CMDR)

| 位元 | 欄位 | 說明 |
|------|------|------|
| 31:24 | CMD | 命令碼 |
| 23:16 | DEVADDR | 目標裝置位址 |
| 15:8 | REGADDR | 暫存器位址 |
| 7:0 | DATALEN | 資料長度 |

#### Control Register (CR)

| 位元 | 名稱 | 說明 |
|------|------|------|
| 0 | ENABLE | I3C 使能 |
| 1 | MODE | 0=Controller, 1=Target |
| 2 | START | 發送 START 條件 |
| 3 | STOP | 發送 STOP 條件 |
| 4 | ACK | 發送 ACK |
| 5 | NACK | 發送 NACK |
| 6 | RX_MODE | 1=接收模式 |
| 7 | TX_MODE | 1=傳輸模式 |

### 2.4 I3C 腳位配置

| 腳位 | 功能 | 說明 |
|------|------|------|
| PB6 | I3C1_SCL | 開汲極輸出 |
| PB7 | I3C1_SDA | 開汲極輸出 |

### 2.5 I3C 初始化序列

```c
hi3c1.Instance = I3C1;
hi3c1.Init.ClockSpeed = 12000000;  // 12 MHz
hi3c1.Init.OwnBusID = 0;
hi3c1.Init.AsynchronousTiming = I3C_ASYNC_TIMING_DISABLE;
hi3c1.Init.BuiltInQueueSize = 8;

// Enable High Drive for SCL/SDA
HAL_I3C_SetDataHoldTime(&hi3c1, I3C_SDA_HOLD_TIME_2CLK);

// Configure timing
HAL_I3C_SetSCLTiming(&hi3c1, 0x11, 0x11, 0x11);

HAL_I3C_Init(&hi3c1);
```

---

## 3. 參考資源

### 3.1 官方文件

| 文件 | 網址 |
|------|------|
| STM32H5 Reference Manual | https://www.st.com/ |
| AN5879 - I3C for STM32H5 | https://www.st.com/resource/en/application_note/an5879 |
| STM32H5 USB Training | https://www.st.com/content/ccc/resource/training/technical/product_training/group1/d6/50/fc/0c/68/4b/40/74/STM32H5-Peripheral-I3C.pdf |
| USB Hardware Guidelines (AN4879) | https://www.st.com/resource/en/application_note/an4879 |

### 3.2 HAL 函式庫

| 函式 | 說明 |
|------|------|
| `HAL_I3C_Init()` | 初始化 I3C |
| `HAL_I3C_Master_Transmit()` | 主動發送 |
| `HAL_I3C_Master_Receive()` | 主動接收 |
| `HAL_I3C_Mem_Write()` | 記憶體寫入 |
| `HAL_I3C_Mem_Read()` | 記憶體讀取 |
| `HAL_I3C_Cmd()` | 發送 CCC 命令 |
| `HAL_USB_Device_Init()` | 初始化 USB 裝置 |

### 3.3 CubeMX 配置建議

1. **USB**: 選擇 Device Only, High Speed
2. **I3C**: 選擇 I3C1, Master Mode
3. **時脈**: USB=48MHz, I3C=12MHz

---

## 4. 暫存器速查表

### USB 常用暫存器

| 功能 | 暫存器 |
|------|--------|
| 設定速度 | `DCFG` |
| 傳輸資料 | `DIEPxTXFSTS`, `DOEPxRXFSTS` |
| 中斷狀態 | `GINTSTS`, `DAINT` |
| FIFO 控制 | `GRXFSIZ`, `DPTXFSIZn` |

### I3C 常用暫存器

| 功能 | 暫存器 |
|------|--------|
| 發送命令 | `I3C_CMDDR` |
| 接收資料 | `I3C_RXR` |
| 傳輸資料 | `I3C_TXDR` |
| 狀態 | `I3C_SR` |
| 時脈配置 | `I3C_CCR`, `I3C_TIMR0` |

---

*最後更新：2026-03-21*
