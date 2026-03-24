# I3C 開發工具總覽

本文件整理 I3C 開發所需的硬體、軟體工具與開發環境。

---

## 開發板推薦

### 評估板

| 型號 | 廠商 | CPU | 特色 | 價格 |
|------|------|-----|------|------|
| **STM32H5 Nucleo-144** | STMicroelectronics | ARM Cortex-M7 @ 280MHz | 完整 I3C 支援，USB OTG | $20-30 |
| **P3H2x4xHN I3C Hub Shield** | NXP | - | Arduino 格式 | $40-50 |
| **USB-I3C Converter** | Renesas | - | 多協定支援 | $50-60 |
| **Binho Nova** | Binho | - | I2C/I3C/SPI | $70-80 |
| **I3C Blaster (RP2040)** | xyphro | ARM Cortex-M0+ | 開源固件 | $5-10 |

### 推薦首選：STM32H5

**為什麼選擇 STM32H5：**
- ARM Cortex-M7 @ 280MHz
- 完整支援 MIPI I3C v1.0
- 內建 USB Device/Host
- 低功耗設計
- 大量參考程式碼
- 價格實惠

---

## 軟體開發環境

### IDE

| 名稱 | 費用 | 支援平台 | 特色 |
|------|------|----------|------|
| **STM32CubeIDE** | 免費 | Windows/Linux/macOS | 官方 IDE，整合 STM32CubeMX |
| **Keil MDK** | 付費 | Windows | 傳統嵌入式開發 |
| **IAR Embedded Workbench** | 付費 | Windows | 高效能編譯器 |
| **PlatformIO** | 免費 | VS Code 擴展 | 跨平台開源 |

### STM32CubeIDE 下載

- 官網：https://www.st.com/en/development-tools/stm32cubeide.html

---

## 燒錄器/調試器

| 型號 | 介面 | 特色 |
|------|------|------|
| **ST-Link V3** | USB | 官方調試器，支援 SWD/JTAG |
| **J-Link** | USB | SEGGER 調試器，高速 |
| **CMSIS-DAP** | USB | 開源方案 |

---

## 通訊協定分析工具

| 名稱 | 廠商 | 用途 |
|------|------|------|
| **Beagle I3C/SPI** | Totalphase | 協定分析/調試 |
| **PGY-I3C-EX-PD** | Prodigy Technovations | I3C 協定分析 |
| **Saleae Logic** | Saleae | 邏輯分析儀 |

---

## 開源專案與函式庫

### STM32 HAL/LL

- **STM32CubeH5** - HAL 函式庫
- **下載**：ST 官網

### TinyUSB

- **官網**：https://github.com/hathach/tinyusb
- **用途**：開源 USB 協定堆疊
- **支援**：CDC、HID、Device Class

### Linux Kernel

- **官網**：https://docs.kernel.org/driver-api/i3c/protocol.html
- **用途**：Linux I3C 驅動開發

---

## Python 開發工具

### pyserial

```bash
pip install pyserial
```

用途：USB CDC 序列通訊

```python
import serial
ser = serial.Serial('COM5', 115200)
ser.write(b'Hello')
```

### pySerialTerminal

```bash
pip install pyserial-asyncio
```

用途：非同步序列通訊

---

## Windows UI 自動化（相關工具）

### pywinauto

```bash
pip install pywinauto
```

用途：Windows 應用程式自動化

### pywin32

```bash
pip install pywin32
```

用途：直接呼叫 Windows API

---

## 快速開始清單

### 硬體準備
- [ ] STM32H5 Nucleo-144 開發板
- [ ] ST-Link V3 燒錄器
- [ ] I3C 感測器模組（如 IMU）

### 軟體安裝
- [ ] STM32CubeIDE
- [ ] STM32CubeH5 HAL
- [ ] Git

### 開發環境設定
- [ ] 建立專案
- [ ] 配置 I3C 外設
- [ ] 配置 USB CDC
- [ ] 測試基本通訊

---

## 參考資源

- ST Microelectronics: https://www.st.com/
- STM32H5 官方頁面: https://www.st.com/en/evaluation-tools/stm32h5-nucleo.html
- MIPI Alliance: https://www.mipi.org/
- USB-IF: https://www.usb.org/

---

*最後更新：2026-03-21*
