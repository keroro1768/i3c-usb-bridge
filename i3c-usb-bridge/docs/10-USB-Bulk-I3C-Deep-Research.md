# USB Bulk + I3C 深度研究報告

## 研究主題
如何在 STM32H5 開發板上實作 USB Bulk Transfer 與 I3C 通訊

---

## 一、相關資源彙整

### 1.1 STM32 USB 開發資源

| 資源 | 網址 | 說明 |
|------|------|------|
| STM32 USB 官方 Wiki | https://wiki.st.com/stm32mcu/wiki/Introduction_to_USB_with_STM32 | USB 基礎教學 |
| STM32 USB 程式碼 | STM32Cube Firmware | 官方範例 |
| USB Made Simple | https://www.usbmadesimple.co.uk/ | USB 協定教學 |
| USB in a Nutshell | https://www.beyondlogic.org/usbnutshell/usb1.shtml | USB 協定深入 |

### 1.2 I3C 開發資源

| 資源 | 網址 | 說明 |
|------|------|------|
| ST AN5879 | https://www.st.com/resource/en/application_note/an5879-introduction-to-i3c-for-stm32-mcus-stmicroelectronics.pdf | I3C for STM32 |
| ST I3C Wiki | https://wiki.st.com/stm32mcu/wiki/Getting_started_with_I3C | I3C 入門教學 |
| NXP AN13952 | https://www.nxp.com/docs/en/application-note/AN13952.pdf | I3C for LPC86x |

### 1.3 TinyUSB 資源

| 資源 | 網址 | 說明 |
|------|------|------|
| TinyUSB GitHub | https://github.com/hathach/tinyusb | 開源 USB 堆疊 |
| TinyUSB STM32 範例 | https://ejaaskel.dev/making-usb-device-with-stm32-tinyusb/ | STM32 + TinyUSB 教學 |
| TinyUSB 應用指南 | https://docs.espressif.com/projects/esp-iot-solution/en/latest/usb/usb_overview/tinyusb_guide.html | ESP-IDF + TinyUSB |

### 1.4 開源專案參考

| 專案 | 網址 | 說明 |
|------|------|------|
| stm32usb-bulk | https://github.com/geoffreymbrown/stm32usb-bulk | STM32 USB Bulk 範例 |
| TinyUSB Custom HID | ST 社群教學 | Custom HID 實作 |

---

## 二、技術實現方案

### 2.1 方案一：使用 TinyUSB（推薦）

**優點：**
- 開源、跨平台
- 支援 STM32H5
- 支援 Bulk 端點
- 程式碼精簡

**實作步驟：**

1. **TinyUSB 專案設定**
```bash
# Clone TinyUSB
git clone https://github.com/hathach/tinyusb.git
cd tinyusb
```

2. **配置 USB 描述符**
```c
// tusb_config.h
#define CFG_TUSB_RHPORT0_MODE   (OPT_MODE_DEVICE | OPT_MODE_HIGH_SPEED)
#define CFG_TUSB_MEM_ALIGN      __attribute__((aligned(4)))
#define CFG_TUSB_MEM_SIZE       (2*1024)

// endpoints
#define EPNUM_BULK_IN   0x81
#define EPNUM_BULK_OUT  0x02
```

3. **描述符配置**
```c
// usb_descriptors.c
#define TUSB_DESC_VID 0x1234
#define TUSB_DESC_PID 0x5678

// Endpoint descriptor for Bulk
static tusb_desc_endpoint_t const bulk_in_desc = {
  .bEndpointAddress = EPNUM_BULK_IN,
  .bmAttributes = { .xfer = TUSB_XFER_BULK },
  .wMaxPacketSize = 512,
  .bInterval = 0
};
```

4. **Bulk 傳輸回調**
```c
void tud_bulk_out_xfer_cb(uint8_t ep_idx, uint32_t xferred_bytes) {
    // 處理接收到的資料
    uint8_t* buffer = (uint8_t*)rhd->ep_out[ep_idx].buf;
    process_i3c_command(buffer, xferred_bytes);
}

bool tud_bulk_in_xfer_cb(uint8_t ep_idx, uint8_t* buffer, uint16_t bufsize) {
    // 發送資料到 PC
    return true;
}
```

### 2.2 方案二：使用 STM32 HAL

**優點：**
- ST 官方支援
- 穩定可靠
- 完整文件

**實作步驟：**

1. **USB 初始化**
```c
// CubeMX 產生的程式碼
MX_USB_Device_Init();

// 配置端點為 Bulk
USBD_Init(&hUsbDeviceFS, &FS_Desc, DEVICE_FS);
USBD_LL_Init(&hUsbDeviceFS);

// 自訂端點配置
#define BULK_EP_IN_ADDR    0x81
#define BULK_EP_OUT_ADDR   0x02
```

2. **處理 Bulk 傳輸**
```c
// USBD_CUSTOM_HID_SendReport_FS 改為 Bulk
USBD_LL_Transmit(&hUsbDeviceFS, BULK_EP_IN_ADDR, buffer, len);
USBD_LL_PrepareReceive(&hUsbDeviceFS, BULK_EP_OUT_ADDR, buffer, 512);
```

---

## 三、I3C 通訊實作

### 3.1 I3C 初始化

```c
// I3C 初始化
void MX_I3C1_Init(void) {
    hi3c1.Instance = I3C1;
    hi3c1.Init.ClockSpeed = I3C_MAX_STANDARD_RATE;
    hi3c1.Init.OwnBusID = 0;
    hi3c1.Init.AsynchronousTiming = I3C_ASYNC_TIMING_DISABLE;
    hi3c1.Init.BuiltInQueueSize = 8;
    
    if (HAL_I3C_Init(&hi3c1) != HAL_OK) {
        Error_Handler();
    }
    
    // 啟用 Dynamic Address Assignment
    HAL_I3C_Cmd(&hi3c1, I3C_ENTDAA, HAL_I3C_DEFAULT_TIMEOUT);
}
```

### 3.2 I3C 讀取感測器

```c
int i3c_read_sensor(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len) {
    return HAL_I3C_Mem_Read(&hi3c1, addr, reg, 
                            I3C_MEM_ADD_SIZE_8BIT, buf, len, 1000);
}

int i3c_write_sensor(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len) {
    return HAL_I3C_Mem_Write(&hi3c1, addr, reg, 
                             I3C_MEM_ADD_SIZE_8BIT, buf, len, 1000);
}
```

---

## 四、通訊協定設計

### 4.1 USB 封包格式

```
[CMD:1][LEN:1][DATA:Len][CRC:1]
```

| 欄位 | 大小 | 說明 |
|------|------|------|
| CMD | 1 byte | 命令碼 |
| LEN | 1 byte | 資料長度 |
| DATA | N bytes | 資料區塊 |
| CRC | 1 byte | CRC-8 校驗 |

### 4.2 命令碼定義

| CMD | 名稱 | 說明 |
|-----|------|------|
| 0x01 | I3C_WRITE | 寫入 I3C 裝置 |
| 0x02 | I3C_READ | 讀取 I3C 裝置 |
| 0x03 | I3C_SCAN | 掃描 I3C 匯流排 |
| 0x04 | I3C_CONFIG | 配置 I3C 參數 |
| 0x05 | DEVICE_RESET | 重置裝置 |
| 0x06 | GET_VERSION | 取得韌體版本 |

### 4.3 回應格式

```
[RESP:1][STATUS:1][LEN:1][DATA:Len][CRC:1]
```

| 欄位 | 說明 |
|------|------|
| RESP | 回應碼 (0x80 + CMD) |
| STATUS | 執行狀態 (0=成功, 其他=錯誤碼) |
| LEN | 資料長度 |
| DATA | 資料 |

---

## 五、效能評估

### 5.1 理論速度

| 介面 | 理論速度 | 實際速度 | 說明 |
|------|----------|----------|------|
| USB High Speed Bulk | 480 Mbps | ~60 MB/s | USB 2.0 |
| I3C SDR | 12.5 Mbps | ~10 Mbps | 預設模式 |
| I3C HDR-DDR | 25 Mbps | ~20 Mbps | 雙倍資料率 |
| I3C HDR-BT/BRL | **100+ Mbps** | **~80 Mbps** | 高速傳輸 |

### 5.2 瓶頸分析

- **USB Bulk**: 足夠應付所有 I3C 模式
- **I3C**: 主要瓶頸，取決於感測器速度
- **結論**: USB Bulk 完全滿足需求

---

## 六、开发工具建议

| 工具 | 用途 |
|------|------|
| STM32CubeIDE | IDE |
| STM32CubeMX | 配置工具 |
| ST-Link V3 | 燒錄/調試 |
| Wireshark + USBPcap | USB 協定分析 |
| Totalphase Beagle | I3C 協定分析 |

---

## 七、參考程式碼結構

```
i3c-usb-bridge-firmware/
├── Core/
│   ├── Inc/
│   │   ├── usb_device.h
│   │   ├── usbd_custom.h
│   │   └── i3c.h
│   └── Src/
│       ├── main.c
│       ├── usb_device.c
│       ├── usbd_custom.c
│       └── i3c.c
├── TinyUSB/
│   └── (TinyUSB 原始碼)
└── Middlewares/
    └── (HAL 驅動程式)
```

---

## 八、結論

1. **TinyUSB 方案較推薦**：開源、彈性大、易於定製
2. **Bulk 傳輸足夠高速**：不會成為瓶頸
3. **需自訂通訊協定**：確保可靠傳輸
4. **參考資源豐富**：有可直接參考的開源專案

---

## 資料來源

- https://wiki.st.com/stm32mcu/wiki/Introduction_to_USB_with_STM32
- https://wiki.st.com/stm32mcu/wiki/Getting_started_with_I3C
- https://github.com/hathach/tinyusb
- https://github.com/geoffreymbrown/stm32usb-bulk
- https://ejaaskel.dev/making-usb-device-with-stm32-tinyusb/
- https://www.st.com/resource/en/application_note/an5879-introduction-to-i3c-for-stm32-mcus-stmicroelectronics.pdf
