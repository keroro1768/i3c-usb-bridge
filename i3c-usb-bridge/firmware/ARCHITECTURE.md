# I3C USB Bridge Firmware 架構說明

## 1. 系統架構圖

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        STM32H5 Firmware                         │
├─────────────────────────────────────────────────────────────────────────────┤
│  ┌──────────────┐     ┌──────────────┐     ┌──────────────┐  │
│  │   USB Layer  │────▶│  Protocol   │────▶│    I3C      │  │
│  │  (TinyUSB)  │◀────│   Handler   │◀────│   Driver    │  │
│  └──────────────┘     └──────────────┘     └──────────────┘  │
│         │                    │                    │              │
│         ▼                    ▼                    ▼              │
│  ┌──────────────┐     ┌──────────────┐     ┌──────────────┐  │
│  │ USB Bulk    │     │   Command   │     │   I3C Bus   │  │
│  │ Endpoints   │     │   Parser    │     │   (SCL/SDA) │  │
│  │ EP1: IN    │     │   CRC Check │     │             │  │
│  │ EP2: OUT   │     │   Response  │     │             │  │
│  └──────────────┘     └──────────────┘     └──────────────┘  │
└─────────────────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                         Host PC (Software)                            │
│  ┌──────────────┐     ┌──────────────┐     ┌──────────────┐      │
│  │  USB Bulk   │────▶│  Protocol   │────▶│  Application │      │
│  │  Driver     │◀────│   Parser    │◀────│    (GUI)    │      │
│  └──────────────┘     └──────────────┘     └──────────────┘      │
└─────────────────────────────────────────────────────────────────────┘
```

---

## 2. 軟體層次

### Layer 1: 硬抽象層 (HAL)
```
┌─────────────────────────────────────┐
│         Main Program               │
│   (main.c - Entry Point)          │
└─────────────────────────────────────┘
              │
              ▼
┌─────────────────────────────────────┐
│      Application Layer             │
│   ┌───────────────────────────┐   │
│   │  protocol.c/h             │   │
│   │  - Command Parser        │   │
│   │  - Response Builder      │   │
│   │  - CRC Calculator       │   │
│   └───────────────────────────┘   │
└─────────────────────────────────────┘
              │
              ▼
┌─────────────────────────────────────┐
│       Driver Layer                 │
│   ┌─────────────┐  ┌────────────┐  │
│   │  i3c.c/h  │  │usb_device.c│  │
│   │            │  │            │  │
│   │ - I3C I/O │  │ - Bulk TX │  │
│   │ - Bus Scan│  │ - Bulk RX │  │
│   └─────────────┘  └────────────┘  │
└─────────────────────────────────────┘
              │
              ▼
┌─────────────────────────────────────┐
│        Hardware Layer (HAL)        │
│   ┌─────────────┐  ┌────────────┐  │
│   │  I3C Periph│  │USB OTG    │  │
│   │  (SCL/SDA)│  │(D+/D-)   │  │
│   └─────────────┘  └────────────┘  │
└─────────────────────────────────────┘
```

---

## 3. 資料流向

### 3.1 PC → I3C 裝置 (寫入)
```
Host PC                  STM32H5                    I3C Sensor
  │                        │                          │
  │ USB Bulk OUT         │                          │
  │ (CMD+DATA)─────────▶│                          │
  │                      │ Protocol Parse         │
  │                      │──▶ Extract CMD/DATA      │
  │                      │                          │
  │                      │ I3C Write              │
  │                      │───────────────────────▶│
  │                      │                          │
  │                      │ Response                │
  │                      │◀──────────────────────│
  │ USB Bulk IN          │                          │
  │ (STATUS)◀───────────│                          │
  │                      │                          │
```

### 3.2 PC → I3C 裝置 (讀取)
```
Host PC                  STM32H5                    I3C Sensor
  │                        │                          │
  │ USB Bulk OUT         │                          │
  │ (CMD_READ)─────────▶│                          │
  │                      │                          │
  │                      │ I3C Read                │
  │                      │───────────────────────▶│
  │                      │◀──────────────────────│
  │                      │ (Sensor Data)          │
  │                      │                          │
  │ USB Bulk IN         │                          │
  │ (DATA)◀────────────│                          │
```

---

## 4. 通訊協定格式

### 4.1 命令封包 (PC → STM32)
```
┌─────┬─────┬─────────┬─────┐
│ CMD │ LEN │  DATA   │ CRC │
│  1B │ 1B  │  N bytes│ 1B  │
└─────┴─────┴─────────┴─────┘
```

### 4.2 回應封包 (STM32 → PC)
```
┌──────┬────────┬─────┬─────────┬─────┐
│ RESP │ STATUS │ LEN │  DATA   │ CRC │
│  1B  │   1B  │ 1B  │ N bytes │ 1B  │
└──────┴────────┴─────┴─────────┴─────┘
```

### 4.3 命令碼定義
| CMD | 功能 | 說明 |
|-----|------|------|
| 0x01 | I3C_WRITE | 寫入 I3C 裝置 |
| 0x02 | I3C_READ | 讀取 I3C 裝置 |
| 0x03 | I3C_SCAN | 掃描 I3C 匯流排 |
| 0x04 | I3C_CONFIG | 配置 I3C 參數 |
| 0x05 | DEVICE_RESET | 重置裝置 |
| 0x06 | GET_VERSION | 取得韌體版本 |

### 4.4 I3C 讀寫格式
```
WRITE: [I3C_ADDR][REG][DATA...]
READ:  [I3C_ADDR][REG][LENGTH]
```

---

## 5. USB 端點配置

### 5.1 端點分配
| 端點 | 方向 | 類型 | 大小 | 用途 |
|------|------|------|------|------|
| EP0 | IN/OUT | Control | 64B | USB 設置 |
| EP1 | IN | Bulk | 512B | I3C 資料上傳 |
| EP2 | OUT | Bulk | 512B | PC 命令下達 |

### 5.2 TinyUSB 配置
```c
// 端點配置
#define EP_BULK_IN    0x81    // EP1, IN
#define EP_BULK_OUT   0x02    // EP2, OUT
#define EP_SIZE       512      // Bulk 端點大小
```

---

## 6. I3C 匯流排配置

### 6.1 腳位分配
| 腳位 | 功能 | 說明 |
|------|------|------|
| PB6 | I3C1_SCL | 時脈線 (開汲極) |
| PB7 | I3C1_SDA | 資料線 (開汲極) |
| PB14 | USB_DM | USB D- |
| PB15 | USB_DP | USB D+ |

### 6.2 I3C 初始化參數
```c
hi3c1.Instance = I3C1;
hi3c1.Init.ClockSpeed = 12000000;  // 12 MHz
hi3c1.Init.OwnBusID = 0;
hi3c1.Init.BuiltInQueueSize = 8;
```

---

## 7. 程式碼結構

### 7.1 檔案組織
```
firmware/
├── main.c              # 主程式入口
├── main.h              # Header 定義
├── i3c.c               # I3C 驅動程式
├── i3c.h
├── protocol.c           # 通訊協定處理
├── protocol.h
├── usb_device.c         # USB 初始化 (TinyUSB)
├── usb_device.h
└── (CubeMX generated)  # HAL 程式碼
    ├── core.c
    ├── i3c.c
    └── usb.c
```

### 7.2 主要函式

**main.c**
```c
int main(void) {
    HAL_Init();              // 初始化 HAL
    SystemClock_Config();    // 配置時脈
    MX_GPIO_Init();         // GPIO 初始化
    MX_I3C1_Init();        // I3C 初始化
    MX_USB_Device_Init();  // USB 初始化
    protocol_init();       // 通訊協定初始化
    
    while(1) {
        protocol_process(); // 處理 USB 命令
        i3c_process();     // 處理 I3C 資料
    }
}
```

**protocol.c**
```c
void protocol_init(void);           // 初始化
void protocol_process(void);       // 處理命令
void protocol_execute(cmd, len);    // 執行命令
void handle_i3c_write(data, len);  // I3C 寫入
void handle_i3c_read(data, len);    // I3C 讀取
void handle_i3c_scan(void);        // I3C 掃描
```

**i3c.c**
```c
void i3c_init(void);               // 初始化
int i3c_write(addr, reg, data, len);  // 寫入
int i3c_read(addr, reg, data, len);   // 讀取
void i3c_scan_bus(void);           // 匯流排掃描
```

---

## 8. 錯誤處理

### 8.1 CRC 錯誤
- 計算接收資料的 CRC
- 與封包中的 CRC 比對
- 不匹配時回傳錯誤碼

### 8.2 I3C 錯誤
| 錯誤碼 | 說明 |
|--------|------|
| 0x01 | 通訊錯誤 |
| 0x02 | 匯流排忙碌 |
| 0x03 | 逾時 |
| 0x04 | 裝置無回應 |

### 8.3 USB 錯誤
- 傳輸失敗時重試 (最多 3 次)
- 斷線自動重連

---

## 9. 效能優化

### 9.1 緩衝區管理
- 雙緩衝區配置 (TX/RX)
- DMA 傳輸減少 CPU 負擔

### 9.2 傳輸優化
- 批量傳輸減少開銷
- 中斷驅動而非輪詢

---

## 10. 擴展性

### 10.1 新增命令
在 protocol.c 中新增：
```c
case CMD_NEW_COMMAND:
    handle_new_command(data, len);
    break;
```

### 10.2 新增感測器支援
在 i3c.c 中新增：
```c
int sensor_read_xxx(uint8_t addr, sensor_data_t *data);
```

---

*最後更新：2026-03-21*
