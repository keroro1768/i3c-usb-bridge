# HID over I3C 與速度瓶頸分析

## 1. HID over I3C 規範現況

### Windows - HID Over I2C

**有的！** Microsoft 制定了 **HID Over I2C** 規範：

- **官方文件**：https://learn.microsoft.com/en-us/windows-hardware/drivers/hid/hid-over-i2c-guide
- **下載連結**：https://download.microsoft.com/download/7/d/d/7dd44bb7-2a7a-4505-ac1c-7227d3d96d5b/hid-over-i2c-protocol-spec-v1-0.docx
- **Windows 8+ 內建驅動**：支援鍵盤、觸控板、觸控螢幕、感測器等

### Linux - HID Over I2C

**也有！** Linux 核心已有 `i2c-hid` 驅動：

- **核心驅動**：https://github.com/torvalds/linux/blob/master/drivers/hid/i2c-hid/
- **ACPI 相容 ID**：`PNP0C50`

### HID Over I3C

**目前沒有專門的 HID Over I3C 規範**，但：

- **MIPI DisCo for I3C** 提供了 OS 識別框架
- 支援 Android、macOS、Windows、Linux
- 官網：https://www.mipi.org/mipi-disco-for-i3c-download

---

## 2. USB 與 I3C 速度瓶頸分析

### 理論速度比較

| 介面 | 速度 | 備註 |
|------|------|------|
| USB Full Speed | 12 Mbps | STM32 大多支援 |
| USB High Speed | 480 Mbps | 需要額外 PHY |
| I3C SDR | 12.5 Mbps | 標準模式 |
| I3C HDR-DDR | 25 Mbps | 雙倍資料率 |
| I3C HDR-BRL | 39 Mbps | 最快模式 |

### 實際傳輸速度（STM32）

| 模式 | 實測速度 | 備註 |
|------|---------|------|
| USB CDC (Full Speed) | ~1 MB/s | 預設配置 |
| USB CDC (優化後) | ~4-5 MB/s | 使用大緩衝區 |
| USB High Speed | ~15 MB/s | 需要外部 PHY |
| I3C SDR | ~1.5 MB/s | 取決於時脈 |
| I3C HDR | ~3-4 MB/s | 高速模式 |

### 瓶頸分析

**USB 端：**
- CDC 預設每次傳輸 64 bytes，影響速度
- 優化方式：增大緩衝區、使用 Bulk 傳輸
- STM32H5 支援 High Speed USB OTG

**I3C 端：**
- 最高 12.5 Mbps (SDR) 或 39 Mbps (HDR)
- 取決於 MCU 時脈配置
- 協議開銷影響實際吞吐量

**系統瓶頸：**
```
PC ← USB (12-480 Mbps) ← STM32 ← I3C (12-39 Mbps) ← 感測器
```

如果 I3C 端是低速感測器（如溫度、濕度），USB 端不會成為瓶頸。
如果需要高速資料傳輸，建議：
1. 使用 USB High Speed
2. 使用 I3C HDR 模式
3. 優化 CDC 緩衝區大小

---

## 3. PDF 轉 Markdown 工具推薦

### 線上工具（推薦）

| 工具 | 網址 | 特色 |
|------|------|------|
| **pdf2md** | pdf2md.morethan.io | 免費、簡單 |
| **DeepPDF** | deeppdf.ai | AI 輔助、高精確度 |
| **NoteGPT** | notegpt.io | 支援摘要生成 |

### 開源工具

| 工具 | 網址 | 特色 |
|------|------|------|
| **Marker** | github.com/datalab-to/marker | 精確、可離線 |
| **Pandoc** | pandoc.org | 萬用轉換器 |

### 安裝 Marker（推薦）

```bash
# 安裝 Python 環境
pip install marker-pdf

# 轉換 PDF 到 Markdown
marker_single /path/to/input.pdf /path/to/output.md
```

---

## 4. 結論

1. **HID Over I2C**：Windows 和 Linux 都有支援
2. **HID Over I3C**：目前沒有專門規範，但可透過 MIPI DisCo 實現類似功能
3. **速度瓶頸**：USB 端通常不是瓶頸，主要取決於 I3C 端感測器速度
4. **PDF 轉 Markdown**：推薦使用 Marker 或線上工具

---

*最後更新：2026-03-21*
