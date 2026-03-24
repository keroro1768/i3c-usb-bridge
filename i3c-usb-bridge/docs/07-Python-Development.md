# Python 開發工具教學

本文檔介紹如何在 Python 環境中開發 USB 轉 I3C Bridge 應用程式。

---

## 1. 環境安裝

### 安裝 Python

```bash
# Windows (使用 winget)
winget install Python.Python.3.12

# 驗證安裝
python --version
```

### 建立虛擬環境

```bash
# 建立專案資料夾
mkdir i3c-bridge
cd i3c-bridge

# 建立虛擬環境
python -m venv venv

# 啟動虛擬環境 (Windows)
venv\Scripts\activate

# 啟動虛擬環境 (Linux/macOS)
source venv/bin/activate
```

---

## 2. 必要套件

### 安裝指令

```bash
pip install pyserial pyusb colorama tabulate
```

### 套件說明

| 套件 | 版本 | 用途 |
|------|------|------|
| pyserial | 最新 | USB CDC 序列通訊 |
| pyusb | 最新 | USB 裝置存取 |
| colorama | 最新 | 彩色輸出 |
| tabulate | 最新 | 表格顯示 |

---

## 3. 基礎範例

### 3.1 序列通訊範例

```python
#!/usr/bin/env python3
"""
I3C Bridge USB 通訊範例
"""
import serial
import time
import sys

class I3CBridge:
    def __init__(self, port, baudrate=115200):
        self.port = port
        self.baudrate = baudrate
        self.ser = None
    
    def connect(self):
        """連接序列阜"""
        try:
            self.ser = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE,
                stopbits=serial.STOPBITS_ONE,
                timeout=1
            )
            print(f"✓ 已連接到 {self.port}")
            return True
        except Exception as e:
            print(f"✗ 連接失敗: {e}")
            return False
    
    def disconnect(self):
        """關閉連接"""
        if self.ser and self.ser.is_open:
            self.ser.close()
            print("✓ 已斷開連接")
    
    def send_command(self, cmd):
        """發送命令"""
        if not self.ser or not self.ser.is_open:
            print("✗ 未連接")
            return None
        
        self.ser.write(cmd.encode())
        time.sleep(0.1)
        
        # 讀取回應
        response = self.ser.read(1024)
        return response
    
    def i3c_write(self, addr, data):
        """I3C 寫入"""
        cmd = f"W{addr:02X}{data.hex()}\n"
        return self.send_command(cmd)
    
    def i3c_read(self, addr, length):
        """I3C 讀取"""
        cmd = f"R{addr:02X}{length:02X}\n"
        return self.send_command(cmd)


# 使用範例
if __name__ == "__main__":
    bridge = I3CBridge("COM5", 115200)
    
    if bridge.connect():
        # 讀取 I3C 裝置
        data = bridge.i3c_read(0x68, 6)
        print(f"讀取資料: {data}")
        
        bridge.disconnect()
```

### 3.2 USB 裝置搜尋

```python
#!/usr/bin/env python3
"""
USB 裝置搜尋工具
"""
import usb.core
import usb.util

def find_i3c_bridge():
    """尋找 I3C Bridge 裝置"""
    # 搜尋 USB 裝置
    devices = usb.core.find(find_all=True)
    
    print("=== USB 裝置列表 ===")
    for dev in devices:
        try:
            print(f"\n裝置 ID: {dev.idVendor:04X}:{dev.idProduct:04X}")
            print(f" Manufacturer: {usb.util.get_string(dev, dev.iManufacturer)}")
            print(f" Product: {usb.util.get_string(dev, dev.iProduct)}")
            print(f" Serial: {usb.util.get_string(dev, dev.iSerialNumber)}")
        except:
            pass

if __name__ == "__main__":
    find_i3c_bridge()
```

---

## 4. 命令協定

### 4.1 命令格式

| 命令 | 格式 | 說明 |
|------|------|------|
| 寫入 | `W<addr><data>` | 寫入 I3C 裝置 |
| 讀取 | `R<addr><len>` | 讀取 I3C 裝置 |
| 掃描 | `S` | 掃描 I3C 裝置 |
| 重置 | `X` | 重置 I3C 匯流排 |

### 4.2 命令範例

```python
# 寫入資料 (0x68 裝置)
bridge.i3c_write(0x68, b'\x6B\x00')

# 讀取 6 位元組
bridge.i3c_read(0x68, 6)

# 掃描 I3C 匯流排
bridge.send_command("S\n")
```

---

## 5. 完整應用程式

### 5.1 I3C 感測器讀取

```python
#!/usr/bin/env python3
"""
I3C IMU 感測器讀取範例
"""
import serial
import time
import struct

class IMUReader:
    """IMU 感測器讀取"""
    
    # IMU 暫存器位址
    ACCEL_XOUT_H = 0x3B
    ACCEL_XOUT_L = 0x3C
    ACCEL_YOUT_H = 0x3D
    ACCEL_YOUT_L = 0x3E
    ACCEL_ZOUT_H = 0x3F
    ACCEL_ZOUT_L = 0x40
    PWR_MGMT_1 = 0x6B
    
    def __init__(self, port):
        self.ser = serial.Serial(port, 115200, timeout=1)
    
    def write_reg(self, reg, value):
        """寫入暫存器"""
        cmd = f"W{0x68:02X}{reg:02X}{value:02X}\n"
        self.ser.write(cmd.encode())
        time.sleep(0.01)
    
    def read_reg(self, reg, length=1):
        """讀取暫存器"""
        cmd = f"R{0x68:02X}{length:02X}\n"
        self.ser.write(cmd.encode())
        time.sleep(0.01)
        return self.ser.read(length)
    
    def init_imu(self):
        """初始化 IMU"""
        # 喚醒 IMU
        self.write_reg(self.PWR_MGMT_1, 0x00)
        time.sleep(0.1)
    
    def read_acceleration(self):
        """讀取加速度"""
        data = self.read_reg(self.ACCEL_XOUT_H, 6)
        if len(data) == 6:
            x = struct.unpack('>h', data[0:2])[0]
            y = struct.unpack('>h', data[2:4])[0]
            z = struct.unpack('>h', data[4:6])[0]
            return x, y, z
        return None, None, None


if __name__ == "__main__":
    imu = IMUReader("COM5")
    imu.init_imu()
    
    print("開始讀取 IMU 資料...")
    print("按下 Ctrl+C 結束\n")
    
    try:
        while True:
            x, y, z = imu.read_acceleration()
            if x is not None:
                print(f"X: {x:6d}  Y: {y:6d}  Z: {z:6d}")
            time.sleep(0.1)
    except KeyboardInterrupt:
        print("\n結束程式")
```

---

## 6. 進階功能

### 6.1 非同步通訊

```bash
pip install pyserial-asyncio
```

```python
import asyncio
import serial_asyncio

async def read_and_process():
    reader, writer = await serial_asyncio.open_serial_connection(
        url='COM5', baudrate=115200
    )
    
    while True:
        data = await reader.read(1024)
        if data:
            print(f"收到: {data}")

asyncio.run(read_and_process())
```

### 6.2 GUI 介面

使用 `tkinter` 或 `PyQt`：

```python
import tkinter as tk
from tkinter import ttk

class I3CBridgeUI:
    def __init__(self, root):
        self.root = root
        self.root.title("I3C Bridge Controller")
        
        # 連接設定
        frame = ttk.LabelFrame(root, text="連接設定")
        frame.pack(padx=10, pady=5)
        
        ttk.Label(frame, text="COM 阜:").grid(row=0, column=0)
        self.port_var = tk.StringVar(value="COM5")
        ttk.Entry(frame, textvariable=self.port_var).grid(row=0, column=1)
        
        ttk.Button(frame, text="連接", command=self.connect).grid(row=0, column=2)
        
        # 資料顯示
        self.text = tk.Text(root, height=20, width=60)
        self.text.pack(padx=10, pady=5)
    
    def connect(self):
        # 連接程式碼
        pass

if __name__ == "__main__":
    root = tk.Tk()
    app = I3CBridgeUI(root)
    root.mainloop()
```

---

## 7. 專案結構建議

```
i3c-bridge/
├── venv/                 # 虛擬環境
├── src/
│   ├── __init__.py
│   ├── bridge.py         # I3C Bridge 通訊類別
│   ├── imu.py           # IMU 感測器
│   └── utils.py         # 工具函式
├── examples/             # 範例程式
│   ├── basic.py
│   └── imu_read.py
├── requirements.txt      # 依賴套件
└── main.py              # 主程式
```

### requirements.txt

```
pyserial>=3.5
pyusb>=1.2.0
colorama>=0.4.6
tabulate>=0.9.0
```

---

## 8. 常見問題

### Q1: 無法開啟序列阜

**解決方案：**
1. 確認阜號正確
2. 檢查是否有其他程式佔用
3. 確認驅動程式已安裝

### Q2: 讀取資料錯誤

**解決方案：**
1. 檢查 USB 連接
2. 確認鮑率正確
3. 增加延遲時間

### Q3:權限不足 (Linux)

**解決方案：**
```bash
sudo usermod -a -G dialout $USER
# 重新登入
```

---

## 9. 參考資源

- pyserial 文件：https://pyserial.readthedocs.io/
- pyusb 文件：https://pyusb.github.io/pyusb/
- Python 官網：https://www.python.org/

---

*最後更新：2026-03-21*
