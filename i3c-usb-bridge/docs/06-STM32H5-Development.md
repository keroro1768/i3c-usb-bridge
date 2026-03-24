# STM32H5 開發工具完整教學

本文檔詳細介紹 STM32H5 開發所需的軟硬體工具。

---

## 1. STM32H5 簡介

### 產品系列

STM32H5 系列是 STMicroelectronics 的高性能 MCU：

| 型號 | 時脈 | Flash | RAM | USB | 封裝 |
|------|-------|-------|-----|-----|------|
| STM32H563 | 280MHz | 2MB | 1MB | OTG | LQFP100 |
| STM32H573 | 280MHz | 2MB | 1MB | OTG + HS | BGA |
| STM32H503 | 250MHz | 128KB | - | Device | UFQFPN32 |

### 特色功能

- **MIPI I3C 支援**：完整支援 I3C v1.0
- **USB OTG**：內建高速 USB OTG
- **安全性**：內建安全管理單元 (SMPS)
- **低功耗**：多種省電模式

---

## 2. 開發板選擇

### STM32H5 Nucleo-144 (Nucleo-144)

**特點：**
- 開源硬體設計
- 支援 Arduino 和 ST morpho 擴展
- 內建 ST-Link V3 調試器

**型號：**
- NUCLEO-H563ZI - STM32H563ZI @ 280MHz
- NUCLEO-H573ZI - STM32H573ZI @ 280MHz

**購買連結：**
- ST eStore
- DigiKey
- Mouser

### Discovery Kit

**型號：**
- STM32H573I-DK - 完整評估套件
- STM32H5B3-DK - 入門套件

---

## 3. 軟體開發環境

### STM32CubeIDE

**官網：** https://www.st.com/en/development-tools/stm32cubeide.html

**系統需求：**
- Windows 10/11 (64-bit)
- Linux (Ubuntu 20.04+)
- macOS 11+

**安裝步驟：**

1. 下載 STM32CubeIDE
2. 執行安裝精靈
3. 選擇安裝路徑
4. 完成安裝

### STM32CubeMX

**用途：** 圖形化晶片配置工具

**功能：**
- 時脈配置
- 外設設定
- 腳位分配
- 程式碼生成

**官網：** https://www.st.com/en/development-tools/stm32cubemx.html

### STM32CubeH5 HAL/LL

**內容：**
- HAL (Hardware Abstraction Layer)
- LL (Low-Layer) API
- USB 驅動程式
- I3C 驅動程式

---

## 4. 燒錄與調試

### ST-Link V3

**特點：**
- USB 介面
- SWD / JTAG 支援
- 虛擬 COM 埠
- 支援 STM32 全系列

**接腳定義：**

| 功能 | SWD | JTAG |
|------|-----|------|
| VCC | 1 | 1 |
| GND | 20 | 4 |
| SWCLK | 9 | 9 |
| SWDIO | 7 | 7 |
| SWO | 13 | 13 |
| RST | 15 | 15 |

### J-Link

**用途：** 專業調試工具

**支援：**
- SWD / JTAG
- 即時追蹤 (ETM/ETB)
- 高速下載

---

## 5. 必備軟體

### Git

```bash
# 安裝 Git
winget install Git.Git
```

### Python

```bash
# 安裝 Python
winget install Python.Python.3.12

# 安裝必要套件
pip install pyserial pyusb
```

### 相關 Python 套件

| 套件 | 用途 |
|------|------|
| pyserial | USB CDC 序列通訊 |
| pyusb | USB 裝置存取 |
| colorama | 彩色輸出 |
| tabulate | 表格輸出 |

---

## 6. 專案建立流程

### Step 1: 新建專案

1. 開啟 STM32CubeIDE
2. File → New → STM32 Project
3. 選擇目標 MCU (STM32H563ZI)
4. 輸入專案名稱
5. 點擊 Finish

### Step 2: 配置時脈

1. 打開 STM32CubeMX 分頁
2. System Core → RCC
3. 啟用 HSE、LSE
4. 配置時脈樹 (280MHz)

### Step 3: 配置 USB

1. Middleware → USB_DEVICE
2. 選擇 CDC 類別
3. 啟用 Virtual COM Port

### Step 4: 配置 I3C

1. Connectivity → I3C
2. 啟用 I3C1
3. 配置 SCL/SDA 腳位

### Step 5: 生成程式碼

1. Project → Generate Code
2. 等待程式碼生成完成

### Step 6: 編譯與燒錄

1. 點擊 Build (Ctrl+B)
2. 點擊 Debug (F11)
3. 選擇 ST-Link 調試器
4. 開始調試

---

## 7. 範例程式

### USB CDC 初始化

```c
void USB_Init(void) {
    /* USB 初始化程式碼 */
    MX_USB_Device_Init();
}
```

### I3C 初始化

```c
void I3C_Init(void) {
    MX_I3C1_Init();
}
```

### 主程式範例

```c
int main(void) {
    /* HAL 初始化 */
    HAL_Init();
    
    /* 系統時脈配置 */
    SystemClock_Config();
    
    /* USB 初始化 */
    USB_Init();
    
    /* I3C 初始化 */
    I3C_Init();
    
    while (1) {
        /* 主迴圈 */
        HAL_Delay(1000);
    }
}
```

---

## 8. 常見問題

### Q1: 無法連接 ST-Link

**解決方案：**
1. 檢查 USB 連接線
2. 確認驅動程式已安裝
3. 按住 Reset 再連接

### Q2: 燒錄失敗

**解決方案：**
1. 確認目標 MCU 正確
2. 檢查 SWD 接線
3. 降低燒錄速度

### Q3: USB CDC 無法識別

**解決方案：**
1. 檢查 USB 線材
2. 確認 VBUS 供電正常
3. 檢查 USB 描述符

---

## 9. 參考資源

### 官方文件
- STM32H5 官方頁面
- STM32H5 資料手冊
- STM32H5 參考手冊

### 應用筆記
- AN5879: Introduction to I3C for STM32H5
- AN5701: I3C bus specification

### 開源專案
- TinyUSB: https://github.com/hathach/tinyusb
- STM32CubeH5: HAL 函式庫

---

## 10. 快速開始清單

- [ ] 購買 STM32H5 Nucleo-144
- [ ] 下載並安裝 STM32CubeIDE
- [ ] 安裝 ST-Link 驅動
- [ ] 下載 STM32CubeH5
- [ ] 建立第一個專案
- [ ] 燒錄測試
- [ ] 配置 USB CDC
- [ ] 配置 I3C
- [ ] 測試通訊

---

*最後更新：2026-03-21*
