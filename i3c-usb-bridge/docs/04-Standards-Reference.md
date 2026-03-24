# I3C 官方標準與開發資源

本文件整理 I3C 相關的官方標準、規範文件下載連結。

---

## MIPI I3C 標準

### 主要規範

| 文件名稱 | 版本 | 說明 |
|----------|------|------|
| MIPI I3C Sensor Interface Specification | 1.0/1.1 | I3C 主要規範 |
| MIPI I3C Basic | 1.0/1.1/1.2 | 精簡版規範（免授權費） |
| MIPI I3C HCI (Host Controller Interface) | 1.0/1.1 | 主控制器介面 |
| MIPI DisCo for I3C | 1.1 | OS 識別框架 |

### 下載連結

- **MIPI I3C 官網**：https://www.mipi.org/specifications/i3c-sensor-specification
- **I3C Basic 下載**：https://www.mipi.org/mipi-i3c-basic-download
- **DisCo for I3C 下載**：https://www.mipi.org/mipi-disco-for-i3c-download

### I3C 特色功能

- **動態位址分配** - 自動分配位址，減少衝突
- **In-Band Interrupt (IBI)** - 目標裝置直接發出中斷
- **Multi-Controller** - 支援多主控器
- **向後相容 I2C** - 可與 I2C 裝置混合使用

---

## USB I3C Device Class

### 規範文件

| 文件名稱 | 版本 | 發布日期 |
|----------|------|----------|
| USB I3C Device Class Specification | 1.0 | 2022年1月 |
| USB I3C Device Class Specification | 1.1 | 2023年1月 |

### 下載連結

- **USB-IF 官網**：https://www.usb.org/sites/default/files/USB%20I3C%20Device%20Class%20Revision%201.1.pdf

### 規範重點

此規範定義了：
- USB 與 I3C 匯流排之間的通訊協定
- 標準化的驅動程式介面
- 跨平台支援（Windows、Linux、macOS）

---

## Microsoft HID over I2C

### 規範文件

| 文件名稱 | 版本 | 說明 |
|----------|------|------|
| HID Over I2C Protocol Specification | 1.0 | Windows HID over I2C |

### 下載連結

- **Microsoft Download**：https://download.microsoft.com/download/7/D/D/7DD44BB7-2A7A-4505-AC1C-7227D3D96D5B/hid-over-i2c-protocol-spec-v1-0.docx

### 規範重點

- 讓 I2C 裝置透過 I2C 匯流排與 Windows 通訊
- 內建 Windows 驅動程式支援
- 適合低功耗應用場景

---

## I3C 速度規格

| 模式 | 時脈 | 實際資料率 | 備註 |
|------|------|-------------|------|
| SDR (預設) | 12.5 MHz | ~11 Mbps | 標準模式 |
| HDR-DDR | 12.5 MHz | ~25 Mbps | 雙倍資料率 |
| HDR-BT | 12.5 MHz | ~100 Mbps | 大量傳輸 |

---

## 電氣特性

| 參數 | 數值 |
|------|------|
| SCL/SDA 電壓 | 1.0V - 3.3V |
| 最大匯流排電容 | 400pF |
| 上拉電阻 | 內建（可選擇性） |

---

## 版本歷史

| 日期 | 版本 | 變更 |
|------|------|------|
| 2016 | I3C 1.0 | 首次發布 |
| 2022 | USB I3C 1.0 | USB 規範發布 |
| 2023 | I3C 1.1 | 功能增強 |
| 2023 | I3C Basic 1.2 | 速度提升 |
| 2023 | USB I3C 1.1 | USB 規範更新 |

---

## 參考資源

- MIPI Alliance: https://www.mipi.org/
- USB-IF: https://www.usb.org/
- Linux Kernel I3C: https://docs.kernel.org/driver-api/i3c/protocol.html

---

*最後更新：2026-03-21*
