# USB I3C Bridge 速度分析報告

> 分析日期：2026-03-21

---

## 一、速度規格與計算

### 1.1 USB 傳輸速度

#### USB 版本與理論速度

| USB 版本 | 理論速度 | 實際速度 | 備註 |
|----------|----------|----------|------|
| USB 1.1 Full Speed | 12 Mbps | ~1 MB/s | |
| USB 2.0 High Speed | 480 Mbps | 30-40 MB/s | 實測極限 |
| USB 3.0 | 5 Gbps | 300-400 MB/s | |

#### USB MSC (Bulk-Only Transport) 速度計算

根據 [NXP Community 討論](https://community.nxp.com/t5/LPC-Microcontrollers/Mass-Storage-transfer-speed/td-p/524313)：

- **FS (Full Speed)**: 每個 Bulk 傳輸至少需要 1ms (SOF timing)
- **HS (High Speed)**: 每 microframe (125μs) 可傳輸

```
計算範例 (USB 2.0 High Speed):
- 時脈: 480 MHz
- 每 microframe: 125 μs
- 每 microframe 最大 bulk packets: ~8-10
- 每 packet 最大: 512 bytes
- 理論: 512 × 10 / 125μs × 8 = ~327 Mbps (協議開銷後)
- 實際: 30-40 MB/s
```

**參考來源：**
- [Super User: USB2.0 speed](https://superuser.com/questions/317217/whats-the-maximum-speed-possible-with-a-usb2-0-drive)
- [USB MSC BOT Spec](https://www.usb.org/sites/default/files/usbmassbulk_10.pdf)

---

### 1.2 I3C 傳輸速度

#### I3C 速度模式

| 模式 | 時脈 | 實際資料率 | 備註 |
|------|------|-------------|------|
| **SDR** (預設) | 12.5 MHz | ~11 Mbps | 單向資料率 |
| **HDR-DDR** | 12.5 MHz | ~25 Mbps | 雙倍資料率 |
| **HDR-BT** | 12.5 MHz | ~up to 100 Mbps | 大量傳輸 |

#### 計算公式

```
SDR 模式:
- 時脈頻率: 12.5 MHz
- 每 bit 時間: 80 ns
- 實際資料率: ~11 Mbps (考慮協定開銷)

HDR-DDR 模式:
- 時脈頻率: 12.5 MHz  
- 每時脈傳 2 bits: 上升+下降緣
- 實際資料率: ~25 Mbps
```

**參考來源：**
- [MIPI I3C 官網](https://www.mipi.org/specifications/i3c-sensor-specification)
- [Wikipedia: I3C bus](https://en.wikipedia.org/wiki/I3C_(bus))
- [MIPI FAQ](https://www.mipi.org/resources/i3c-frequently-asked-questions)

---

## 二、瓶頸分析

### 2.1 系統瓶頸示意

```
┌─────────────────────────────────────────────────────────────────┐
│                        USB I3C Bridge                          │
├─────────────────────────────────────────────────────────────────┤
│                                                                 │
│   PC 應用程式                                                   │
│       │                                                        │
│       ▼ 30-40 MB/s (USB 2.0 HS)                               │
│   ┌─────────┐                                                  │
│   │ USB MSC │  ◄── 瓶頸1: USB 速度                            │
│   │ (MSC)   │                                                  │
│   └─────────┘                                                  │
│       │                                                        │
│       ▼                                                        │
│   ┌─────────────────┐                                          │
│   │ SCSI Vendor Cmd │  ◄── 瓶頸2: 命令解析開銷                  │
│   │   處理         │                                           │
│   └─────────────────┘                                          │
│       │                                                        │
│       ▼  ~11 Mbps (I3C SDR)                                    │
│   ┌─────────┐                                                  │
│   │ I3C Bus │  ◄── 瓶頸3: I3C 速度                            │
│   └─────────┘                                                  │
│       │                                                        │
│       ▼                                                        │
│   I3C 裝置                                                     │
│                                                                 │
└─────────────────────────────────────────────────────────────────┘
```

### 2.2 瓶頸對照表

| 階段 | 速度 | 瓶頸等級 |
|------|------|----------|
| USB 2.0 High Speed | 30-40 MB/s | ⭐⭐⭐ (主要) |
| SCSI 命令處理 | 取決於 MCU | ⭐⭐ |
| I3C SDR | ~11 Mbps | ⭐⭐⭐ (I3C 端) |
| I3C HDR-DDR | ~25 Mbps | ⭐⭐ |

---

## 三、實際傳輸速度預估

### 3.1 理論最大速度

| 傳輸類型 | 瓶頸 | 預估速度 |
|----------|------|----------|
| PC → I3C 裝置 | I3C (11 Mbps) | ~1.3 MB/s |
| I3C 裝置 → PC | I3C (11 Mbps) | ~1.3 MB/s |

### 3.2 計算範例

```
情境：從 I3C 感測器讀取 1KB 資料

I3C SDR 模式:
- 時脈: 12.5 MHz
- 每位元: 80ns
- 實際傳輸: ~11 Mbps
- 1KB = 8192 bits
- 傳輸時間: 8192 / 11,000,000 = 0.74 ms
- 加上協定開銷: ~1-2 ms

加上 USB 傳輸:
- USB MSC 延遲: ~1-5 ms
- 總延遲: ~2-7 ms
```

---

## 四、不同硬體方案速度比較

### 4.1 USB 版本比較

| 方案 | USB 版本 | USB 速度 | I3C 速度 | 瓶頸 |
|------|----------|----------|----------|------|
| Blue Pill | USB 1.1 FS | ~1 MB/s | 11 Mbps | USB |
| STM32F4 | USB 2.0 HS | 30-40 MB/s | 11 Mbps | I3C |
| STM32H5 | USB 2.0 HS | 30-40 MB/s | 11-25 Mbps | I3C |

### 4.2 I3C 模式影響

| I3C 模式 | 速度 | 需求 |
|----------|------|------|
| SDR | ~11 Mbps | 標準 |
| HDR-DDR | ~25 Mbps | 需要 MCU 支援 |
| HDR-BT | ~100 Mbps | 需要高階 MCU |

---

## 五、結論

### 5.1 速度瓶頸

1. **主要瓶頸：I3C 速度**
   - SDR 模式只有 11 Mbps
   - 即使 USB 可達 40 MB/s，I3C 端只有 ~1.3 MB/s

2. **USB 不是瓶頸**
   - USB 2.0 HS 速度足夠應付 I3C 流量

### 5.2 實際效能

| 場景 | 預估延遲 |
|------|----------|
| I3C 讀取 1KB | 2-7 ms |
| I3C 寫入 1KB | 2-7 ms |
| I3C 裝置掃描 | 10-50 ms |

### 5.3 速度總結

- **USB MSC 速度**: 30-40 MB/s (USB 2.0)
- **I3C 速度**: 11-25 Mbps (取決於模式)
- **實際傳輸**: ~1-3 MB/s (受 I3C 限制)

---

## 參考來源

1. [USB MSC BOT 規範](https://www.usb.org/sites/default/files/usbmassbulk_10.pdf)
2. [NXP: Mass Storage transfer speed](https://community.nxp.com/t5/LPC-Microcontrollers/Mass-Storage-transfer-speed/td-p/524313)
3. [Super User: USB2.0 maximum speed](https://superuser.com/questions/317217/whats-the-maximum-speed-possible-with-a-usb2-0-drive)
4. [MIPI I3C 官網](https://www.mipi.org/specifications/i3c-sensor-specification)
5. [MIPI I3C FAQ](https://www.mipi.org/resources/i3c-frequently-asked-questions)
6. [Wikipedia: I3C bus](https://en.wikipedia.org/wiki/I3C_(bus))

---

*最後更新：2026-03-21*
