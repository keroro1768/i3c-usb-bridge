# USB Virtual Storage 深度研究報告

## 研究主題
如何在 STM32 上實現 USB Virtual Storage (虛擬 USB 隨身碟)，無需安裝驅動程式

---

## 一、USB Mass Storage Device (MSC) 介紹

### 1.1 什麼是 USB MSC？

USB MSC (Mass Storage Device) 是一種讓裝置模擬成 USB 隨身碟的協定。

| 特性 | 說明 |
|------|------|
| 類別代碼 | 0x08 (Mass Storage) |
| 子類別 | SCSI Block Command (SBC) |
| 通訊協定 | Bulk-Only Transport (BOT) |
| 優點 | Windows 內建驅動，無需安裝 |

### 1.2 為什麼推薦 USB MSC？

| 方案 | 驅動程式 | 複雜度 | 速度 |
|------|----------|--------|------|
| USB CDC (VCP) | 內建 | 簡單 | 中 |
| **USB MSC** | **內建** | **中等** | **快** |
| USB Bulk | 自訂 | 複雜 | 快 |
| USB HID | 內建 | 簡單 | 慢 |

---

## 二、STM32 USB MSC 實作方案

### 2.1 STM32Cube 範例

| 範例名稱 | 位置 | 說明 |
|----------|------|------|
| USB_Device/MSC_Standalone | STM32CubeFW | 標準 MSC 範例 |
| USB_Device/MSC_EMulated | STM32CubeFW | 模擬儲存 |

### 2.2 官方參考資源

| 資源 | 網址 |
|------|------|
| ST USB Wiki | https://wiki.st.com/stm32mcu/wiki/Introduction_to_USB_with_STM32 |
| STM32 USB Device Library | STM32CubeFW/Middlewares/ST/STM32_USB_Device_Library |
| MSC 應用筆記 | AN4879 - USB hardware guidelines |

---

## 三、Windows Win32 API 存取 USB Storage

### 3.1 Setup API - 列舉 USB 裝置

```cpp
#include <windows.h>
#include <setupapi.h>
#include <devguid.h>
#include <initguid.h>

// 列舉 USB 儲存裝置
void EnumerateUSBStorage() {
    HDEVINFO hDevInfo;
    SP_DEVICE_INTERFACE_DATA devInterfaceData;
    PSP_DEVICE_INTERFACE_DETAIL_DATA pDevDetail;
    DWORD dwSize;
    
    // 取得 USB 儲存裝置 GUID
    hDevInfo = SetupDiGetClassDevs(&GUID_DEVINTERFACE_USB_DEVICE, 
                                      NULL, NULL, 
                                      DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    
    if (hDevInfo == INVALID_HANDLE_VALUE) return;
    
    // 列舉裝置
    devInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
    DWORD dwIndex = 0;
    
    while (SetupDiEnumDeviceInterfaces(hDevInfo, NULL, 
                                       &GUID_DEVINTERFACE_USB_DEVICE,
                                       dwIndex, &devInterfaceData)) {
        // 取得裝置詳細資訊
        SetupDiGetDeviceInterfaceDetail(hDevInfo, &devInterfaceData,
                                        NULL, 0, &dwSize, NULL);
        
        pDevDetail = (PSP_DEVICE_INTERFACE_DETAIL_DATA)malloc(dwSize);
        pDevDetail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);
        
        if (SetupDiGetDeviceInterfaceDetail(hDevInfo, &devInterfaceData,
                                            pDevDetail, dwSize, 
                                            &dwSize, NULL)) {
            // 開啟裝置
            HANDLE hDevice = CreateFile(pDevDetail->DevicePath,
                                         GENERIC_READ | GENERIC_WRITE,
                                         FILE_SHARE_READ | FILE_SHARE_WRITE,
                                         NULL, OPEN_EXISTING, 0, NULL);
            
            if (hDevice != INVALID_HANDLE_VALUE) {
                // 存取裝置...
                CloseHandle(hDevice);
            }
        }
        
        free(pDevDetail);
        dwIndex++;
    }
    
    SetupDiDestroyDeviceInfoList(hDevInfo);
}
```

### 3.2 存取磁碟區 - Volume API

```cpp
#include <windows.h>
#include <winioctl.h>

// 取得 USB 磁碟代碼
void GetUSBDriveLetter() {
    DWORD dwMask = GetLogicalDrives();
    DWORD dwDriveType;
    char szDriveName[4] = "A:\\";
    
    for (int i = 0; i < 26; i++) {
        if (dwMask & (1 << i)) {
            szDriveName[0] = 'A' + i;
            dwDriveType = GetDriveType(szDriveName);
            
            // 檢查是否為可移除裝置 (USB)
            if (dwDriveType == DRIVE_REMOVABLE) {
                printf("USB Drive: %s\n", szDriveName);
                
                // 取得磁碟編號
                STORAGE_DEVICE_NUMBER sdn;
                char szDeviceName[256];
                sprintf(szDeviceName, "\\\\.\\%c:", 'A' + i);
                
                HANDLE hDevice = CreateFile(szDeviceName,
                                            GENERIC_READ,
                                            FILE_SHARE_READ | FILE_SHARE_WRITE,
                                            NULL, OPEN_EXISTING, 0, NULL);
                
                if (hDevice != INVALID_HANDLE_VALUE) {
                    DWORD dwBytesReturned;
                    if (DeviceIoControl(hDevice, IOCTL_STORAGE_GET_DEVICE_NUMBER,
                                        NULL, 0, &sdn, sizeof(sdn),
                                        &dwBytesReturned, NULL)) {
                        printf("  Device Number: %d\n", sdn.DeviceNumber);
                    }
                    CloseHandle(hDevice);
                }
            }
        }
    }
}
```

### 3.3 讀寫 USB 磁碟 - CreateFile + WriteFile

```cpp
// 讀取 USB 磁碟磁區
BOOL ReadSector(LPCWSTR lpDeviceName, DWORD dwSectorSize, 
                DWORD dwSectorNum, LPBYTE lpBuffer) {
    HANDLE hDevice = CreateFile(lpDeviceName, GENERIC_READ,
                                FILE_SHARE_READ | FILE_SHARE_WRITE,
                                NULL, OPEN_EXISTING, FILE_FLAG_NO_BUFFERING, NULL);
    
    if (hDevice == INVALID_HANDLE_VALUE) return FALSE;
    
    // 設定讀取位置
    LARGE_INTEGER liPosition;
    liPosition.QuadPart = dwSectorNum * dwSectorSize;
    SetFilePointerEx(hDevice, liPosition, NULL, FILE_BEGIN);
    
    // 讀取資料
    DWORD dwBytesRead;
    BOOL bResult = ReadFile(hDevice, lpBuffer, dwSectorSize, &dwBytesRead, NULL);
    
    CloseHandle(hDevice);
    return bResult;
}

// 寫入 USB 磁碟磁區
BOOL WriteSector(LPCWSTR lpDeviceName, DWORD dwSectorSize,
                 DWORD dwSectorNum, LPBYTE lpBuffer) {
    HANDLE hDevice = CreateFile(lpDeviceName, GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE,
                                NULL, OPEN_EXISTING, FILE_FLAG_NO_BUFFERING, NULL);
    
    if (hDevice == INVALID_HANDLE_VALUE) return FALSE;
    
    LARGE_INTEGER liPosition;
    liPosition.QuadPart = dwSectorNum * dwSectorSize;
    SetFilePointerEx(hDevice, liPosition, NULL, FILE_BEGIN);
    
    DWORD dwBytesWritten;
    BOOL bResult = WriteFile(hDevice, lpBuffer, dwSectorSize, &dwBytesWritten, NULL);
    
    CloseHandle(hDevice);
    return bResult;
}
```

---

## 四、Firmware 實作 - USB MSC

### 4.1 系統架構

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

### 4.2 STM32CubeMX 配置

| 選項 | 設定 |
|------|------|
| Middleware | USB_DEVICE |
| USB Class | Mass Storage Device (MSC) |
| USB Mode | Device Only |
| USB Speed | High Speed (480 Mbps) |

### 4.3 USB 描述符

```c
// USB 描述符 - MSC 類別
#define USB_DEVICE_CLASS_MSC           0x08
#define USB_DEVICE_SUBCLASS_MSC       0x06    // SCSI Block Command
#define USB_DEVICE_PROTOCOL_MSC        0x50    // Bulk-Only Transport
```

### 4.4 MSC  Callback 函式

```c
// usbd_storage_if.c

// 讀取區塊
int8_t STORAGE_Read_FS(uint8_t lun, 
                        uint8_t *buf, 
                        uint32_t blk_addr, 
                        uint16_t blk_len) {
    // 從內部儲存讀取資料
    memcpy(buf, &storage_disk[lun][blk_addr * BLOCK_SIZE], 
           blk_len * BLOCK_SIZE);
    return USBD_OK;
}

// 寫入區塊
int8_t STORAGE_Write_FS(uint8_t lun, 
                         uint8_t *buf, 
                         uint32_t blk_addr, 
                         uint16_t blk_len) {
    // 寫入到內部儲存
    memcpy(&storage_disk[lun][blk_addr * BLOCK_SIZE], 
           buf, blk_len * BLOCK_SIZE);
    return USBD_OK;
}

// 取得容量
int8_t STORAGE_GetCapacity_FS(uint8_t lun, 
                                uint32_t *block_num, 
                                uint16_t *block_size) {
    *block_num = DISK_SIZE / BLOCK_SIZE;
    *block_size = BLOCK_SIZE;
    return USBD_OK;
}

// 取得狀態
int8_t STORAGE_IsReady_FS(uint8_t lun) {
    return USBD_OK;
}
```

### 4.5 儲存介面選項

| 儲存類型 | 優點 | 缺點 | 適用場景 |
|----------|------|------|----------|
| 內部 Flash | 無額外元件 | 容量小 | 小型資料記錄 |
| 外接 SD Card | 容量大 | 需要額外硬體 | 資料擷取 |
| RAM Disk | 速度快 | 揮發性 | 暫存資料 |

---

## 五、虛擬磁碟檔案系統

### 5.1 FAT12/FAT16 配置

```
┌────────────────────────────────────────┐
│           Boot Sector (512B)         │
├────────────────────────────────────────┤
│  FSInfo (512B)                       │
├────────────────────────────────────────┤
│  FAT Table 1 (12KB)                    │
├────────────────────────────────────────┤
│  FAT Table 2 (12KB)  [可選]           │
├────────────────────────────────────────┤
│  Root Directory (32 sectors)           │
├────────────────────────────────────────┤
│  Data Cluster (實際檔案存放區)         │
└────────────────────────────────────────┘
```

### 5.2 簡化版 TinyFAT

```c
// 簡化 FAT12 檔案系統
#define FAT12_MAX_FILES     16
#define FAT12_CLUSTER_SIZE  512

typedef struct {
    char filename[11];      // 8.3 格式
    uint8_t size[4];       // 檔案大小
    uint16_t start_cluster; // 起始叢集
    uint8_t attr;          // 屬性
} FAT12_Entry;

// 初始化 FAT12
void fat12_init(uint8_t *disk_buffer) {
    // 設定 boot sector
    disk_buffer[510] = 0x55;  // AA55
    disk_buffer[511] = 0xAA;
    
    // 初始化 FAT
    disk_buffer[1] = 0xFF;
    disk_buffer[2] = 0xFF;
}

// 寫入檔案
int fat12_write_file(uint8_t *disk, 
                     const char *filename, 
                     uint8_t *data, 
                     uint32_t size) {
    // 找到空目錄 entry
    // 配置 FAT 叢集鏈
    // 寫入資料
}
```

---

## 六、完整範例程式

### 6.1 主程式

```c
#include "main.h"
#include "usb_device.h"
#include "usbd_core.h"
#include "usbd_msc.h"

extern USBD_HandleTypeDef hUsbDeviceFS;

int main(void) {
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USB_Device_Init();
    
    printf("USB MSC Virtual Storage v1.0\r\n");
    
    while (1) {
        // 主迴圈 - 可加入其他處理
        HAL_Delay(1000);
    }
}
```

### 6.2 儲存介面

```c
// usbd_storage_if.c
#define STORAGE_LUN_NBR          1
#define STORAGE_BLK_NBR          1000
#define STORAGE_BLK_SIZ          512

uint8_t storage_disk[STORAGE_LK_NBR][STORAGE_BLK_NBR * STORAGE_BLK_SIZ];

int8_t STORAGE_Init(uint8_t lun) {
    memset(storage_disk[lun], 0, sizeof(storage_disk[lun]));
    return USBD_OK;
}

int8_t STORAGE_Read(uint8_t lun, uint8_t *buf, 
                    uint32_t blk_addr, uint16_t blk_len) {
    memcpy(buf, &storage_disk[lun][blk_addr * STORAGE_BLK_SIZ],
           blk_len * STORAGE_BLK_SIZ);
    return USBD_OK;
}

int8_t STORAGE_Write(uint8_t lun, uint8_t *buf,
                     uint32_t blk_addr, uint16_t blk_len) {
    memcpy(&storage_disk[lun][blk_addr * STORAGE_BLK_SIZ],
           buf, blk_len * STORAGE_BLK_SIZ);
    return USBD_OK;
}
```

---

## 七、Windows 應用程式

### 7.1 讀取虛擬磁碟

```cpp
#include <windows.h>
#include <stdio.h>

int main() {
    // 等待 USB 裝置
    char drive_letter = 0;
    
    // 搜尋 USB 磁碟
    DWORD dwMask = GetLogicalDrives();
    for (int i = 0; i < 26; i++) {
        if (dwMask & (1 << i)) {
            char szRoot[] = "A:\\";
            szRoot[0] = 'A' + i;
            
            if (GetDriveType(szRoot) == DRIVE_REMOVABLE) {
                drive_letter = 'A' + i;
                break;
            }
        }
    }
    
    if (!drive_letter) {
        printf("USB Storage not found!\n");
        return -1;
    }
    
    printf("Found USB Storage: %c:\n", drive_letter);
    
    // 開啟並讀取
    char filename[256];
    sprintf(filename, "%c:\\data.bin", drive_letter);
    
    FILE *fp = fopen(filename, "rb");
    if (fp) {
        fread(buffer, 1, size, fp);
        fclose(fp);
    }
    
    return 0;
}
```

---

## 八、方案比較

| 方案 | 驅動 | 速度 | 複雜度 | 備註 |
|------|------|------|--------|------|
| USB CDC | 免 | ~1 MB/s | 簡單 | 現有方案 |
| USB MSC | 免 | ~10 MB/s | 中等 | **推薦** |
| USB Bulk | 需自訂 | ~60 MB/s | 複雜 | 最高效能 |
| WebUSB | 免 | ~60 MB/s | 中等 | 瀏覽器專用 |

---

## 九、結論

### 推薦方案：USB MSC (Mass Storage Device)

1. **免驅動程式** - Windows 內建支援
2. **實作相對簡單** - STM32Cube 提供完整範例
3. **速度足夠** - High Speed 可達 10+ MB/s
4. **相容性好** - 跨平台支援

### 開發重點

1. 使用 STM32CubeMSC_Standalone 範例為基礎
2. 實作自訂儲存介面 (RAM/Flash/SD)
3. 可選配 FAT 檔案系統
4. Windows 端用標準檔案 API 存取

---

## 參考資源

- ST USB Wiki: https://wiki.st.com/stm32mcu/wiki/Introduction_to_USB_with_STM32
- STM32Cube USB Device Library
- Microsoft Win32 USB API: https://docs.microsoft.com/en-us/windows/win32/usb/
- USB Mass Storage Class Specification

---

*最後更新：2026-03-21*
