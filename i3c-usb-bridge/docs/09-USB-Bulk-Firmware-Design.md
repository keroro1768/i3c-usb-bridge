# USB Bulk Transfer + I3C Firmware 開發計畫

## 為什麼不用 USB CDC？

| 傳輸方式 | 速度 | 延遲 | 適用場景 |
|----------|------|------|----------|
| USB CDC | ~1-5 MB/s | 高 | 簡單通訊、除錯 |
| **USB Bulk** | **~15-60 MB/s** | **低** | **高速資料傳輸** |

**CDC 問題：**
- 虛擬 COM 阜，有協議開銷
- 作業系統緩衝延遲
- 不適合大量即時資料

---

## USB Bulk Transfer 優點

1. **高速傳輸** - 直接數據端點，無協議開銷
2. **低延遲** - 適合即時資料
3. **稳定可靠** - 有錯誤檢測機制
4. **跨平台** - Windows/Linux/macOS 都有驅動

---

## 系統架構

```
┌─────────────┐     USB Bulk      ┌──────────────────┐
│   Host PC   │◄────────────────►│   STM32H5        │
│             │                   │   (Firmware)     │
└─────────────┘                   └────────┬─────────┘
                                           │
                                           │ I3C
                                           ▼
                                    ┌──────────────┐
                                    │ I3C Sensors  │
                                    │ (IMU, etc)   │
                                    └──────────────┘
```

### USB 端點配置

| 端點 | 方向 | 類型 | 大小 | 用途 |
|------|------|------|------|------|
| EP0 | IN/OUT | Control | 64B | 設置/命令 |
| EP1 | IN | Bulk | 512B | I3C → PC 資料 |
| EP2 | OUT | Bulk | 512B | PC → I3C 命令 |

### 通訊協定

**命令格式：**
```
[CMD:1B][LEN:1B][DATA:LenB][CRC:1B]
```

| CMD | 說明 |
|-----|------|
| 0x01 | I3C 寫入 |
| 0x02 | I3C 讀取 |
| 0x03 | I3C 掃描 |
| 0x04 | 配置 I3C 時脈 |
| 0x05 | 重置 |

---

## Firmware 開發重點

### 1. USB Driver (TinyUSB)

```c
// USB Bulk 端點配置
#define EP_BULK_IN  0x81
#define EP_BULK_OUT 0x02

// 初始化 USB Bulk
void usb_init(void) {
    tusb_init();
    tusb_desc_init();
}

// Bulk 傳輸回調
void tud_bulk_out_xfer_cb(uint8_t ep_idx, uint32_t xferred_bytes) {
    // 處理接收到的命令
    process_bulk_command(rx_buffer, xferred_bytes);
}
```

### 2. I3C Driver

```c
// I3C 初始化
void i3c_init(void) {
    HAL_I3C_Master_Init(&hi3c1, &i3c_config);
    HAL_I3C_Cmd(&hi3c1, I3C_ENTDAA); // 進入 DA 模式
}

// I3C 讀取感測器資料
int i3c_read_sensor(uint8_t addr, uint8_t reg, uint8_t *buf, uint16_t len) {
    return HAL_I3C_Mem_Read(&hi3c1, addr << 1, reg, 
                            I3C_MEM_ADD_SIZE_8BIT, buf, len, 1000);
}
```

### 3. 資料流向

```
I3C Sensor → I3C Buffer → USB EP1 (Bulk IN) → PC
PC Command → USB EP2 (Bulk OUT) → Parse → I3C
```

---

## 預期效能

| 項目 | 數值 |
|------|------|
| USB 理論速度 | 480 Mbps (High Speed) |
| USB 實際速度 | ~60 MB/s |
| I3C SDR | ~1.5 MB/s |
| I3C HDR | ~3-4 MB/s |

**瓶頸在 I3C 端**，USB 端足夠！

---

## 開發工具

- **IDE**: STM32CubeIDE
- **USB 堆疊**: TinyUSB
- **燒錄器**: ST-Link V3
- **調試**: USB 端點監控

---

## 下一步

1. [ ] 設計 USB Bulk 通訊協定
2. [ ] 實作 TinyUSB Bulk 端點
3. [ ] 整合 I3C 驅動程式
4. [ ] 開發 Host 端 Python 庫
5. [ ] 測試傳輸速度

---

*最後更新：2026-03-21*
