# USB 轉 I3C Bridge 完整教學

## 什麼是 I3C？

**I3C (Improved Inter-Integrated Circuit)** 是由 **MIPI Alliance** 開發的改良型匯流排標準，是 I2C 的升級版本。

### I3C vs I2C 比較

| 特性 | I2C | I3C |
|------|-----|-----|
| 最大時脈 | 400kHz | 12.5 MHz |
| 位址分配 | 靜態（需手動設定） | 動態（自動分配） |
| 中斷 | 需額外線路 | In-Band Interrupt (IBI) |
| 功耗 | 較高 | 較低 |
| 熱插拔 | 不支援 | 支援 Hot-Join |

---

## 為什麼需要 USB 轉 I3C Bridge？

在開發 I3C 裝置時，你需要：
1. **電腦連接 I3C 匯流排** - 透過 USB 介面
2. **調試與燒錄** - 電腦作為 Host 控制 I3C 裝置
3. **資料傳輸** - 讀取感測器數據

---

## USB I3C Device Class 標準

**USB-IF** 發布了官方標準規範：
- USB I3C Device Class Specification v1.0 (2022年1月)
- USB I3C Device Class Specification v1.1 (2023年1月)

**官網下載：** https://www.usb.org/sites/default/files/USB%20I3C%20Device%20Class%20Revision%201.1.pdf

**優點：**
- 標準化驅動程式，無需自訂
- 跨平台支援（Windows、Linux、macOS）
- 可直接與現有 USB 系統整合

---

## 硬體選擇

### 推薦開發板

| 型號 | 廠商 | 特色 |
|------|------|------|
| **STM32H5** | STMicroelectronics | ARM Cortex-M7，完整 I3C 支援 |
| **P3H2x4xHN I3C Hub** | NXP | Arduino Shield 格式 |
| **USB-I3C Converter** | Renesas | 多協定支援 |
| **Binho Nova** | Binho | 支援 I2C/I3C/SPI |

### 首選方案：STM32H5

**為什麼選擇 STM32H5：**
- ARM Cortex-M7 @ 280MHz
- 完整支援 MIPI I3C v1.0
- 內建 USB Device/Host
- 大量參考程式碼
- 價格合理

---

## 軟體架構

### 系統架構圖

```
┌──────────────────┐      USB      ┌──────────────────┐
│   Host PC        │◄─────────────►│  STM32H5 MCU     │
│   (Python/API)   │               │  (USB Device)    │
└──────────────────┘               └────────┬─────────┘
                                           │
                                           │ I3C Bus
                                           ▼
                                    ┌──────────────┐
                                    │ I3C Sensors  │
                                    │ (IMU, Temp,  │
                                    │  Pressure)   │
                                    └──────────────┘
```

### 軟體層次

| 層次 | 技術選擇 |
|------|----------|
| USB Layer | TinyUSB (開源) |
| I3C Driver | STM32 HAL / LL |
| API | USB CDC (Virtual COM) |
| Host Software | Python (pyserial) |

---

## 實作步驟

### Step 1: 準備硬體

1. 購買 STM32H5 Nucleo-144 開發板
2. 準備 ST-Link 燒錄器
3. 連接 I3C 感測器（如 IMU）

### Step 2: 環境設定

```bash
# 安裝 STM32CubeIDE
# 下載 STM32H5 HAL 函式庫
```

### Step 3: 開發 USB 驅動

```c
// 初始化 USB Device
void USB_Init(void) {
    // USB CDC 設定
    // 虛擬 COM 連接埠
}
```

### Step 4: 開發 I3C 驅動

```c
// I3C 初始化
void I3C_Init(void) {
    // 設定 SCL/SDA 腳位
    // 配置為開汲極輸出
}

// 發送資料
uint8_t I3C_Send(uint8_t addr, uint8_t *data, uint16_t len) {
    // I3C 協議發送
}
```

### Step 5: Host 端 Python 程式

```python
import serial

# 開啟序列連接埠
ser = serial.Serial('COM5', 115200)

# 發送 I3C 命令
def i3c_write(addr, data):
    cmd = f"W{addr:02X}{data.hex()}\n"
    ser.write(cmd.encode())

# 讀取 I3C資料
def i3c_read(addr, length):
    cmd = f"R{addr:02X}{length:02X}\n"
    ser.write(cmd.encode())
    return ser.read(length)
```

---

## I3C 協議基礎

### 基本指令格式

| 類型 | 格式 | 說明 |
|------|------|------|
| Start | S | 開始訊號 |
| Address + W | A[7:0] + 0 | 寫入目標位址 |
| Address + R | A[7:0] + 1 | 讀取目標位址 |
| Data | D[7:0] | 資料位元組 |
| Stop | P | 停止訊號 |

### CCC 命令 (Common Command Codes)

| 代碼 | 功能 |
|------|------|
| 0x00 | ENEC (Enable Events) |
| 0x06 | SETDASA (設定動態位址) |
| 0x07 | SETNEWDA (設定新位址) |
| 0x08 | GETMXDS (取得最大速率) |

---

## 傳輸模式

### SDR 模式 (Single Data Rate)
- 預設模式
- 速率：12.5 MHz
- 半雙工傳輸

### HDR 模式 (High Data Rate)
- **HDR-DDR**: 雙倍資料率 (25 MHz)
- **HDR-TSL**: 三星期的資料傳輸 (30 MHz)
- **HDR-BRL**: 脈衝回應模式 (39 MHz)

---

## 範例專案

### 讀取 IMU 感測器

```python
import serial
import time

ser = serial.Serial('COM5', 115200, timeout=1)

# I3C IMU 地址
IMU_ADDR = 0x68

# 初始化 IMU
def init_imu():
    # 寫入設定暫存器
    ser.write(bytes([IMU_ADDR << 1, 0x6B, 0x00]))
    time.sleep(0.1)

# 讀取加速度資料
def read_accel():
    ser.write(bytes([IMU_ADDR << 1, 0x3B]))  # X-Axis High
    data = ser.read(6)
    x = (data[0] << 8) | data[1]
    y = (data[2] << 8) | data[3]
    z = (data[4] << 8) | data[5]
    return x, y, z

if __name__ == '__main__':
    init_imu()
    while True:
        x, y, z = read_accel()
        print(f"X: {x}, Y: {y}, Z: {z}")
        time.sleep(0.1)
```

---

## 參考資源

### 官方標準
- MIPI I3C: https://www.mipi.org/specifications/i3c-sensor-specification
- USB I3C Device Class: https://www.usb.org/sites/default/files/USB%20I3C%20Device%20Class%20Revision%201.1.pdf
- ST AN5879: STM32H5 I3C 應用筆記

### 開發工具
- STM32CubeIDE: https://www.st.com/en/development-tools/stm32cubeide.html
- STM32H5 Nucleo: https://www.st.com/en/evaluation-tools/stm32h5-nucleo.html

### 開源專案
- TinyUSB: https://github.com/hathach/tinyusb
- Linux I3C Driver: https://docs.kernel.org/driver-api/i3c/protocol.html

---

## 常見問題

### Q1: I3C 與 I2C 可以共存嗎？
可以，I3C 設計為向後相容 I2C，可以在同一匯流排上同時使用兩種協定。

### Q2: 需要外部上拉電阻嗎？
I3C 內建上拉電阻，但根據匯流排長度和裝置數量，可能需要額外上拉。

### Q3: USB I3C Device Class 驅動程式在哪裡？
Windows 10/11 已內建支援，無需額外安裝驅動。

---

## 下一步

1. **購買硬體** - STM32H5 評估板
2. **下載規範** - USB I3C Device Class Specification
3. **建立開發環境** - STM32CubeIDE
4. **實作基本通訊** - USB CDC + I3C 讀寫

---

*本文件將持續更新*
