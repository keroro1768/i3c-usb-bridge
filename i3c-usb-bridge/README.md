# I3C USB Bridge 開發專案

[![GitHub stars](https://img.shields.io/github/stars/kerorotw1768/i3c-usb-bridge)](https://github.com/kerorotw1768/i3c-usb-bridge/stargazers)
[![GitHub forks](https://img.shields.io/github/forks/kerorotw1768/i3c-usb-bridge)](https://github.com/kerorotw1768/i3c-usb-bridge/network)

USB to I3C Bridge Board 開發專案 - 從研究到實作

---

## 📁 專案結構

```
i3c-usb-bridge/
├── README.md                          # 專案說明
├── docs/                              # 文件目錄
│   ├── 01-I3C-Protocol-Research.md   # I3C 協議研究
│   ├── 03-USB-I3C-Bridge-Tutorial.md # 實作教學
│   ├── 04-Standards-Reference.md     # 官方標準
│   ├── 05-Development-Tools.md       # 開發工具
│   ├── 06-STM32H5-Development.md     # STM32H5 開發
│   ├── 07-Python-Development.md      # Python 開發
│   ├── 08-HID-I3C-Speed-Analysis.md  # HID 速度分析
│   ├── 09-USB-Bulk-Firmware-Design.md    # USB Bulk 韌體設計
│   ├── 10-USB-Bulk-I3C-Deep-Research.md  # USB Bulk 深度研究
│   ├── 11-USB-Virtual-Storage-Win32API.md # USB Virtual Storage
│   ├── 12-Speed-Analysis.md           # 速度分析報告
│   ├── 13-I3C-Hot-Join-Tutorial.md  # Hot-Join 教學
│   ├── 14-HID-over-I3C-Speculation.md # HID over I3C 推測
│   ├── 15-I3C-Host-Client-Development.md # Host/Client 開發資源
│   ├── MIPI-I3C-Basic-v1.2.md        # MIPI I3C Basic 規範
│   └── pdf/                          # PDF 資源
│
├── firmware/                          # USB Bulk Transfer 韌體
│   ├── ARCHITECTURE.md               # 系統架構
│   ├── REGISTER_SPEC.md               # 暫存器規格
│   ├── i3c.c / i3c.h                # I3C 驅動
│   ├── main.c                        # 主程式
│   └── protocol.c / protocol.h       # 通訊協定
│
├── firmware-virtual-storage/          # USB MSC (Virtual Storage) 韌體
│   ├── README.md                     # 方案說明
│   └── 12-Development-Plan.md        # 完整開發計畫 (C++)
│
└── software/                         # 電腦端軟體
    └── i3c-bridge-gui.py            # Python GUI
```

---

## 📚 文件導覽

### 🔰 新手入門
| 文件 | 說明 |
|------|------|
| [I3C 協議研究](docs/01-I3C-Protocol-Research.md) | I3C 基礎概念、通訊格式 |
| [USB I3C Bridge 教學](docs/03-USB-I3C-Bridge-Tutorial.md) | 從零開始實作 |

### 📖 開發參考
| 文件 | 說明 |
|------|------|
| [官方標準](docs/04-Standards-Reference.md) | MIPI I3C / USB I3C 規範 |
| [開發工具](docs/05-Development-Tools.md) | 硬體/軟體工具推薦 |
| [STM32H5 開發](docs/06-STM32H5-Development.md) | STM32H5 開發指南 |
| [Python 開發](docs/07-Python-Development.md) | Python 端軟體開發 |

### 🔬 技術研究
| 文件 | 說明 |
|------|------|
| [HID 速度分析](docs/08-HID-I3C-Speed-Analysis.md) | HID 傳輸速度評估 |
| [USB Bulk 韌體設計](docs/09-USB-Bulk-Firmware-Design.md) | USB Bulk 方案 |
| [USB Bulk 深度研究](docs/10-USB-Bulk-I3C-Deep-Research.md) | USB Bulk 詳細分析 |
| [USB Virtual Storage](docs/11-USB-Virtual-Storage-Win32API.md) | USB MSC 虛擬磁碟方案 |
| [Virtual Storage 開發計畫](firmware-virtual-storage/12-Development-Plan.md) | C++ + SCSI Vendor Command |

### 📄 規範文件
| 文件 | 說明 |
|------|------|
| [MIPI I3C Basic v1.2](docs/MIPI-I3C-Basic-v1.2.md) | MIPI I3C Basic 規範 (480頁) |
| [USB I3C Device Class 1.1](docs/pdf/USB-I3C-Device-Class-1.1.pdf) | USB I3C 規範 PDF |

---

## 🛠️ 兩種傳輸方案

### 方案一：USB Bulk Transfer
- **位置**：`firmware/`
- **特色**：自訂協定，高速傳輸
- **電腦端**：Python pyserial
- **速度**：~60 MB/s

### 方案二：USB MSC (Virtual Storage) ⭐ 推薦
- **位置**：`firmware-virtual-storage/`
- **特色**：免驅動程式，虛擬磁碟識別 + SCSI Vendor Command
- **電腦端**：C++ (IOCTL_SCSI_PASS_THROUGH_DIRECT)
- **速度**：~10 MB/s
- **優點**：
  - ✅ Windows 內建驅動
  - ✅ 虛擬磁碟方便識別裝置
  - ✅ SCSI Vendor Command 高速傳輸

---

## 🔧 技術 stack

| 類別 | 技術 |
|------|------|
| MCU | STM32H5 (ARM Cortex-M7, 2MB Flash) |
| USB | USB Device (Bulk/MSC) |
| I3C | MIPI I3C v1.0/v1.2 |
| Firmware IDE | STM32CubeIDE |
| Host Software | Python / C++ |
| 開發板 | NUCLEO-H563ZI |

---

## 📊 專案狀態

- [x] I3C 協議研究
- [x] USB Bulk Transfer 方案設計
- [x] USB MSC (Virtual Storage) 方案設計
- [x] MIPI I3C Basic v1.2 規範取得
- [ ] 購買開發板 (NUCLEO-H563ZI)
- [ ] 實作 USB MSC Firmware
- [ ] 開發 C++ 應用程式
- [ ] 整合測試

---

## 🔗 相關連結

- [GitHub Repo](https://github.com/kerorotw1768/i3c-usb-bridge)
- [Issues](https://github.com/kerorotw1768/i3c-usb-bridge/issues)
- [MIPI I3C 官網](https://www.mipi.org/specifications/i3c-sensor-specification)
- [USB I3C 規範](https://www.usb.org/sites/default/files/USB%20I3C%20Device%20Class%20Revision%201.1.pdf)

---

## 📄 License

MIT License

---

*歡迎貢獻！請開 Issue 或 Pull Request*
