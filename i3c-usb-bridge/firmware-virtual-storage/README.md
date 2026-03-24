# USB I3C Bridge - Virtual Storage (MSC) Firmware

本資料夾包含 USB Virtual Storage (MSC Mass Storage Device) 方案的韌體。

## 方案說明

USB MSC 方案讓 STM32 模擬成 USB 隨身碟，電腦無需安裝驅動程式即可識別。

### 優點
- ✅ 免驅動程式 - Windows 內建支援
- ✅ 實作相對簡單 - STM32Cube 提供完整範例
- ✅ 速度足夠 - High Speed 可達 10+ MB/s
- ✅ 相容性好 - 跨平台支援

### 缺點
- ⚠️ 虛擬磁碟無法寫入（Windows 安全機制）
- ⚠️ 需要實作 FAT 檔案系統

## 系統架構

```
┌─────────────────────────────────────────────────────────────┐
│                    STM32H5 Firmware                       │
├─────────────────────────────────────────────────────────────┤
│  ┌──────────────┐    ┌──────────────┐    ┌────────────┐ │
│  │ USB Device  │◄───│   USB MSC   │◄───│  Storage  │ │
│  │   Layer     │    │   Class     │    │  Interface│ │
│  └──────────────┘    └──────────────┘    └────────────┘ │
│         │                    │                   │         │
│         ▼                    ▼                   ▼         │
│  ┌──────────────┐    ┌──────────────┐    ┌────────────┐ │
│  │   PCD Driver │    │   SCSI      │    │  RAM/SD   │ │
│  │ (HAL)        │    │   Layer     │    │  Disk     │ │
│  └──────────────┘    └──────────────┘    └────────────┘ │
└─────────────────────────────────────────────────────────────┘
```

## 開發資源

- ST USB Wiki: https://wiki.st.com/stm32mcu/wiki/Introduction_to_USB_with_STM32
- STM32Cube USB Device Library
- USB Mass Storage Class Specification

## 相關文件

- `docs/11-USB-Virtual-Storage-Win32API.md` - 詳細技術報告

---

*本方案與 firmware/ 目錄下的 USB Bulk Transfer 方案分開存放*
