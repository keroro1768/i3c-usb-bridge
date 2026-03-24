# USB MSC 開發板方案完整規劃 (C++ 版本)

> **重要更新**：電腦端應用程式使用 **C++**，虛擬磁碟僅用於**識別裝置**，真正的資料傳輸透過 **SCSI Vendor Command** 完成！

---

## 一、方案架構

### ST 官方 USB MSC 範例

| 來源 | 網址 |
|------|------|
| **STM32CubeH5** | STM32CubeFW → Projects → USB_Device → MSC_Standalone |
| **ST 官方 GitHub** | [stm32-usbx-examples](https://github.com/STMicroelectronics/stm32-usbx-examples) |
| **Community 教學** | [ControllersTech](https://controllerstech.com/stm32-usb-msc/) |
| **Embetronicx** | [USB MSC RAM](https://embetronicx.com/tutorials/microcontrollers/stm32/stm32-usb-device-msc/) |

### 1.1 系統架構

```
┌─────────────────────────────────────────────────────────────────┐
│                     Windows C++ 應用程式                        │
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐    │
│  │  搜尋 USB   │    │  SCSI Pass  │    │   I3C 資料  │    │
│  │  虛擬磁碟   │───►│  Through     │◄───│   處理      │    │
│  │  (識別)     │    │  (資料傳輸) │    │             │    │
│  └──────────────┘    └──────────────┘    └──────────────┘    │
└─────────────────────────────────────────────────────────────────┘
                                    │
              ┌─────────────────────┴─────────────────────┐
              │           SCSI Vendor Command (0xC0-0xFF) │
              │                   (Bulk-Only Transport)  │
              ▼                                           ▼
┌─────────────────────────────────────────────────────────────────┐
│                     STM32H5 開發板                              │
│  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐   │
│  │ USB Device   │◄───│ MSC + Vendor │◄───│  I3C Master  │   │
│  │ (MSC Class)  │    │  Command     │    │  控制        │   │
│  └──────────────┘    └──────────────┘    └──────────────┘   │
│         │                                                │       │
│         │  虛擬磁碟 (512KB)                              │       │
│         │  - 用於識別裝置                                │       │
│         │  - 容量: 1000 sectors                         │       │
│         ▼                                                ▼       │
│  ┌──────────────┐                               ┌──────────────┐
│  │ I3C 裝置    │                               │  (預留)      │
│  │ (感測器)    │                               │              │
│  └──────────────┘                               └──────────────┘
└─────────────────────────────────────────────────────────────────┘
```

### 1.2 運作流程

```
步驟 1: 識別裝置
  PC  ──搜尋磁碟──► 虛擬磁碟 (512KB, "I3C-BRIDGE")
         ◄──────────
         找到特定容量磁碟機

步驟 2: 發送命令
  PC  ──SCSI Vendor Cmd (0xC0)──► STM32
         │                              │
         │                              ▼
         │                        解析命令
         │                              │
         ▼                              ▼
  Bulk OUT Endpoint           I3C Master 控制
         │                              │
         │                              ▼
         │                        I3C 目標裝置
         │                              │
         ◄──────────────────────────────
         (Bulk IN Endpoint 回傳資料)

步驟 3: 接收回應
  PC  ◄──SCSI Status─── STM32
```

---

## 二、SCSI Vendor Command 設計

### 2.1 Command Block Wrapper (CBW) 格式

```
┌──────────────────────────────────────────────────────────────┐
│  Field          │ Offset  │ Size   │ Description            │
├─────────────────┼─────────┼────────┼────────────────────────┤
│ Signature       │  0      │ 4      │ 0x55534243 ('USBC')   │
│ Tag             │  4      │ 4      │ Command Tag           │
│ DataLength      │  8      │ 4      │ Transfer Length       │
│ Flags           │  12     │ 1      │ 0x00=Out, 0x80=In    │
│ LUN             │  13     │ 1      │ Logical Unit Number   │
│ CDB Length      │ 14      │ 1      │ CDB Length (≤16)     │
│ CDB             │ 15      │ 16     │ SCSI Command          │
└──────────────────────────────────────────────────────────────┘
```

### 2.2 CDB (Command Data Block) - Vendor Specific

```
┌──────────────────────────────────────────────────────────────┐
│  Byte │ Description                                          │
├────────┼───────────────────────────────────────────────────── │
│   0   │ Operation Code: 0xC0-0xFF (Vendor Specific)        │
│  1-2  │ Vendor-specific                                      │
│   3   │ I3C Command Code:                                    │
│       │   0x01 = I3C WRITE                                   │
│       │   0x02 = I3C READ                                    │
│       │   0x03 = I3C SCAN DEVICES                           │
│       │   0x04 = GET STATUS                                  │
│   4   │ I3C Target Address (7-bit)                          │
│   5   │ Data Length (low)                                    │
│   6   │ Data Length (high)                                   │
│  7-15 │ Reserved                                             │
└──────────────────────────────────────────────────────────────┘
```

### 2.3 命令碼定義

| CDB[3] | 命令 | 說明 |
|--------|------|------|
| 0x01 | I3C_WRITE | 寫入 I3C 裝置 |
| 0x02 | I3C_READ | 讀取 I3C 裝置 |
| 0x03 | I3C_SCAN | 掃描 I3C 裝置 |
| 0x04 | GET_STATUS | 取得 Bridge 狀態 |
| 0x05 | I3C_WRITE_READ | 寫入後讀取 (Repeated Start) |

---

## 三、Windows C++ 應用程式

### 3.1 專案結構

```
software/
├── i3c-bridge-msc/
│   ├── i3c_bridge.h          # 主標頭檔
│   ├── i3c_bridge.cpp        # 主程式
│   ├── scsi_handler.cpp      # SCSI Pass-Through 處理
│   ├── disk_discovery.cpp    # 虛擬磁碟搜尋
│   ├── protocol.cpp          # 通訊協定
│   └── i3c-bridge.sln       # Visual Studio 方案
│
├── CMakeLists.txt            # CMake 建置
└── README.md
```

### 3.2 虛擬磁碟識別

```cpp
#include <windows.h>
#include <SetupAPI.h>
#include <devguid.h>

// 識別 I3C Bridge 磁碟
bool FindI3CBridgeDisk(char* driveLetter, DWORD bufferSize) {
    HDEVINFO hDevInfo;
    SP_DEVICE_INTERFACE_DATA devInterfaceData;
    
    // 取得 USB 儲存裝置
    hDevInfo = SetupDiGetClassDevs(&GUID_DEVINTERFACE_DISK, 
                                      NULL, NULL, 
                                      DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    
    // 列舉所有磁碟
    for (DWORD i = 0; ; i++) {
        devInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
        if (!SetupDiEnumDeviceInterfaces(hDevInfo, NULL, 
                                         &GUID_DEVINTERFACE_DISK,
                                         i, &devInterfaceData)) {
            break;
        }
        
        // 取得磁碟資訊
        // ...
        
        // 檢查容量是否為 512KB (1000 sectors * 512 bytes)
        STORAGE_DEVICE_NUMBER sdn;
        if (DeviceIoControl(hDevice, IOCTL_STORAGE_GET_DEVICE_NUMBER,
                           NULL, 0, &sdn, sizeof(sdn), &bytes, NULL)) {
            // 檢查是否為我們的裝置
            // 可以通過序列號或 Vendor ID 辨識
        }
    }
    
    SetupDiDestroyDeviceInfoList(hDevInfo);
    return found;
}
```

### 3.3 SCSI Pass-Through 傳輸

```cpp
#include <ntddscsi.h>

// SCSI Pass-Through 結構
#pragma pack(push, 1)
struct SCSI_VENDOR_COMMAND {
    SCSI_PASS_THROUGH spt;
    BYTE Sense[18];
    BYTE Data[512];  // 最大傳輸大小
};
#pragma pack(pop)

// 發送 Vendor Command
bool SendVendorCommand(HANDLE hDevice, 
                       BYTE command, 
                       BYTE i3cAddr,
                       BYTE* sendData, 
                       DWORD sendLen,
                       BYTE* recvData, 
                       DWORD* recvLen) {
    
    SCSI_VENDOR_COMMAND sptd;
    ZeroMemory(&sptd, sizeof(sptd));
    
    // 建立 CDB
    sptd.spt.Length = sizeof(SCSI_PASS_THROUGH);
    sptd.spt.CdbLength = 16;
    sptd.spt.DataIn = SCSI_IOCTL_DATA_IN;
    sptd.spt.DataTransferLength = max(sendLen, *recvLen);
    sptd.spt.TimeOutValue = 1000;  // 1秒超時
    
    // CDB[0] = Vendor Specific Opcode (0xC0)
    sptd.spt.Cdb[0] = 0xC0;  // Vendor Command
    sptd.spt.Cdb[1] = 0x00;  // Vendor specific
    sptd.spt.Cdb[2] = 0x00;
    sptd.spt.Cdb[3] = command;  // I3C Command
    sptd.spt.Cdb[4] = i3cAddr;  // I3C Address
    
    // 資料長度
    sptd.spt.Cdb[5] = (BYTE)(sendLen & 0xFF);
    sptd.spt.Cdb[6] = (BYTE)((sendLen >> 8) & 0xFF);
    
    // 複製資料
    if (sendLen > 0 && sendData != NULL) {
        CopyMemory(sptd.Data, sendData, sendLen);
    }
    
    // 發送命令
    DWORD returned;
    BOOL result = DeviceIoControl(hDevice, 
                                   IOCTL_SCSI_PASS_THROUGH_DIRECT,
                                   &sptd, sizeof(sptd),
                                   &sptd, sizeof(sptd),
                                   &returned, NULL);
    
    if (result && recvLen > 0) {
        *recvLen = min(returned, *recvLen);
        CopyMemory(recvData, sptd.Data, *recvLen);
    }
    
    return result != FALSE;
}
```

### 3.4 I3C 通訊類別

```cpp
class I3CBridge {
public:
    I3CBridge();
    ~I3CBridge();
    
    // 連接 Bridge
    bool Connect();
    
    // 發送 I3C 命令
    bool I3CWrite(BYTE address, const BYTE* data, DWORD len);
    bool I3CRead(BYTE address, BYTE* data, DWORD len);
    
    // 掃描裝置
    std::vector<BYTE> ScanDevices();
    
    // 取得狀態
    bool GetStatus(BRIDGE_STATUS* status);
    
private:
    HANDLE m_hDisk;
    char m_driveLetter;
};
```

### 3.5 使用範例

```cpp
#include "i3c_bridge.h"

int main() {
    I3CBridge bridge;
    
    // 連接 Bridge
    if (!bridge.Connect()) {
        printf("找不到 I3C Bridge 裝置!\n");
        return -1;
    }
    
    printf("已連接到 I3C Bridge\n");
    
    // 掃描 I3C 裝置
    auto devices = bridge.ScanDevices();
    printf("找到 %zu 個 I3C 裝置:\n", devices.size());
    for (auto addr : devices) {
        printf("  - 0x%02X\n", addr);
    }
    
    // 寫入資料
    BYTE writeData[] = {0x01, 0x02, 0x03};
    bridge.I3CWrite(0x68, writeData, sizeof(writeData));
    
    // 讀取資料
    BYTE readData[256];
    DWORD readLen = sizeof(readData);
    bridge.I3CRead(0x68, readData, &readLen);
    
    return 0;
}
```

---

## 四、STM32 Firmware

### 4.1 目錄結構

```
firmware-virtual-storage/
├── Core/
│   ├── Inc/
│   │   ├── main.h
│   │   └── i3c_bridge.h
│   └── Src/
│       ├── main.c
│       ├── i3c_bridge.c      # MSC + Vendor Command
│       └── i3c_master.c     # I3C 控制
│
├── USB/
│   └── Device/
│       └── usbd_storage_if.c  # MSC 儲存介面
│
└── CMakeLists.txt
```

### 4.2 Vendor Command 處理

```c
// usbd_storage_if.c

// SCSI 命令處理
int8_t STORAGE_Read(uint8_t lun, uint8_t *buf, 
                    uint32_t blk_addr, uint16_t blk_len) {
    
    // 檢查是否為 Vendor Command
    // 透過特定的 LUN 或命令碼識別
    
    return USBD_OK;
}

int8_t STORAGE_Write(uint8_t lun, uint8_t *buf,
                     uint32_t blk_addr, uint16_t blk_len) {
    
    // 分析 SCSI CDB
    if (blk_addr == VENDOR_CMD_LUN) {
        // 解析 Vendor Command
        handle_vendor_command(buf);
        return USBD_OK;
    }
    
    // 一般儲存操作 (虛擬磁碟)
    memcpy(&storage_disk[blk_addr * STORAGE_BLK_SIZ],
           buf, blk_len * STORAGE_BLK_SIZ);
    
    return USBD_OK;
}

// Vendor Command 處理
void handle_vendor_command(uint8_t* cdb) {
    BYTE cmd = cdb[3];  // I3C Command Code
    BYTE i3cAddr = cdb[4];
    WORD dataLen = *(WORD*)&cdb[5];
    
    switch (cmd) {
        case CMD_I3C_WRITE:
            i3c_master_transmit(i3cAddr, &cdb[7], dataLen);
            break;
            
        case CMD_I3C_READ:
            i3c_master_receive(i3cAddr, response_buf, dataLen);
            // 透過 Bulk IN Endpoint 回傳
            break;
            
        case CMD_I3C_SCAN:
            scan_i3c_devices(response_buf);
            break;
            
        case CMD_GET_STATUS:
            get_bridge_status(response_buf);
            break;
    }
}
```

### 4.3 I3C Master 控制

```c
// i3c_master.c

typedef struct {
    uint8_t addr;       // 7-bit I3C address
    uint8_t pid[8];     // Provisional ID
    uint8_t bcr;        // Bus Characteristic Register
    uint8_t dcr;        /* Device Characteristic Register */
    uint16_t hdrts;     /* HDR Timestamp */
} I3C_Device_t;

I3C_Device_t i3c_devices[8];
uint8_t i3c_device_count = 0;

// I3C 掃描
int scan_i3c_devices(uint8_t* output) {
    i3c_device_count = 0;
    
    // 廣播 ENTDAA
    uint8_t addr = 0x08;
    for (int i = 0; i < 10; i++) {
        if (i3c_master_poll_addr(addr)) {
            i3c_devices[i3c_device_count++].addr = addr;
        }
        addr++;
    }
    
    // 輸出結果
    memcpy(output, &i3c_device_count, 1);
    memcpy(output + 1, i3c_devices, i3c_device_count);
    
    return i3c_device_count;
}
```

---

## 五、所需工具

### 5.1 開發環境

| 工具 | 用途 | 備註 |
|------|------|------|
| Visual Studio 2022 | C++ IDE | Community 版免費 |
| STM32CubeIDE | Firmware 開發 | 免費 |
| STM32CubeH5 | Firmware Package | ST 官網下載 |

### 5.2 C++ 函式庫

| 函式庫 | 用途 | 取得 |
|--------|------|------|
| Windows SDK | DeviceIoControl, SCSI | VS 安裝時包含 |
| SetupAPI | 裝置列舉 | Windows SDK |
| ntddscsi.h | SCSI Pass-Through | Windows SDK |

### 5.3 硬體選項

#### 選項一：NUCLEO-H563ZI (推薦)

| 項目 | 規格 |
|------|------|
| MCU | STM32H563ZI (Cortex-M7) |
| Flash | 2 MB |
| RAM | 640 KB |
| USB | USB OTG High Speed |
| 價格 | ~NT$600 |
| 優點 | 官方支援完整，無需額外線路 |

#### 選項二：Blue Pill (STM32F103C8T6) 💰最便宜

| 項目 | 規格 |
|------|------|
| MCU | STM32F103C8T6 (Cortex-M3) |
| Flash | 64 KB |
| RAM | 20 KB |
| USB | Full Speed (12 Mbps) |
| 價格 | ~NT$60-100 (蝦皮/淘寶) |

**相關開源專案**：
- [BluePillUSB](https://github.com/SyntaxColoring/BluePillUSB) - 從零實現 USB MSC
- [STM32-BluePill-MSD-VCP](https://github.com/viteo/STM32-BluePill-MSD-VCP) - MSC + VCP 複合裝置
- [USB_mass_storage_bootloader](https://github.com/abaletinskikh/USB_mass_storage_bootloader) - bootloader 方案

**注意**：需外接 USB D+ 1.5kΩ 上拉電阻（原板可能錯配 10kΩ）

---

## 六、建置步驟

1. **STM32 端**
   - 使用 STM32CubeMX 配置 USB MSC
   - 在 `usbd_storage_if.c` 加入 Vendor Command 處理
   - 實作 I3C Master 控制

2. **Windows 端**
   - 建立 Visual Studio C++ 主控台專案
   - 加入 Windows SDK 引用
   - 實作磁碟搜尋 + SCSI Pass-Through
   - 編譯 Release 版本

3. **測試**
   - 燒錄 Firmware 到開發板
   - 執行 C++ 程式
   - 驗證 I3C 通訊

---

## 七、結論

### 方案優點

- ✅ **免驅動** - USB MSC 內建 Windows 支援
- ✅ **高速傳輸** - SCSI Bulk 最高 60 MB/s
- ✅ **C++ 效能** - 低延遲，即時通訊
- ✅ **識別簡單** - 虛擬磁碟方便搜尋

### 關鍵技術

- **虛擬磁碟** - 仅用于识别设备
- **SCSI Vendor Command** - 实际数据传输
- **IOCTL_SCSI_PASS_THROUGH_DIRECT** - Windows API

---

*最後更新：2026-03-21*
