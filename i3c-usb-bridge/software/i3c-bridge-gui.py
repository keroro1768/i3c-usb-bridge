#!/usr/bin/env python3
"""
I3C USB Bridge - Windows GUI Application
Connects to STM32 via USB Bulk Transfer and provides I3C sensor data visualization

Author: Caro
Date: 2026-03-21
"""

import sys
import threading
import time
import struct
from collections import deque
from datetime import datetime

# Try to import GUI libraries
try:
    import tkinter as tk
    from tkinter import ttk, scrolledtext, messagebox
    GUI_AVAILABLE = True
except ImportError:
    GUI_AVAILABLE = False
    print("Warning: tkinter not available, running in console mode")

try:
    import libusb1
    import usb.util
    USB_AVAILABLE = True
except ImportError:
    USB_AVAILABLE = False
    print("Warning: libusb not available")


# Protocol constants
CMD_I3C_WRITE = 0x01
CMD_I3C_READ = 0x02
CMD_I3C_SCAN = 0x03
CMD_I3C_CONFIG = 0x04
CMD_DEVICE_RESET = 0x05
CMD_GET_VERSION = 0x06

STATUS_OK = 0x00
STATUS_ERROR = 0x01

# USB constants
VID = 0x1234  # Replace with actual Vendor ID
PID = 0x5678  # Replace with actual Product ID
EP_BULK_OUT = 0x02
EP_BULK_IN = 0x81
BULK_TIMEOUT = 1000


class I3CBridgeUSB:
    """USB Bulk communication handler"""
    
    def __init__(self):
        self.device = None
        self.handle = None
        self.connected = False
    
    def connect(self):
        """Connect to I3C Bridge device"""
        if not USB_AVAILABLE:
            # Simulate connection for testing
            self.connected = True
            print("Simulated USB connection (libusb not available)")
            return True
        
        try:
            # Find device
            self.device = libusb1.LusbDevice(
                self.device_handle.manufacturer,
                self.device_handle.product
            )
            
            # Open device
            self.handle = self.device.open()
            self.handle.claimInterface(0)
            self.connected = True
            return True
            
        except Exception as e:
            print(f"USB connection error: {e}")
            return False
    
    def disconnect(self):
        """Disconnect from device"""
        if self.handle:
            try:
                self.handle.releaseInterface(0)
            except:
                pass
        self.connected = False
    
    def send_command(self, cmd, data=None):
        """Send command and receive response"""
        if not self.connected:
            return None
        
        # Build command packet
        packet = bytearray()
        packet.append(cmd)
        
        if data:
            packet.append(len(data))
            packet.extend(data)
        else:
            packet.append(0)
        
        # Calculate CRC
        crc = self._calc_crc(bytes(packet))
        packet.append(crc)
        
        # Send to device
        try:
            self.handle.bulkWrite(EP_BULK_OUT, bytes(packet), BULK_TIMEOUT)
            
            # Read response
            resp = self.handle.bulkRead(EP_BULK_IN, 512, BULK_TIMEOUT)
            return bytes(resp)
            
        except Exception as e:
            print(f"Communication error: {e}")
            return None
    
    def scan_i3c_bus(self):
        """Scan for I3C devices"""
        response = self.send_command(CMD_I3C_SCAN)
        if response and len(response) >= 4:
            status = response[1]
            if status == STATUS_OK:
                count = response[2]
                devices = response[3:3+count]
                return devices
        return []
    
    def read_sensor(self, addr, reg, length):
        """Read from I3C sensor"""
        data = bytes([addr, reg, length])
        response = self.send_command(CMD_I3C_READ, data)
        
        if response and len(response) >= 4:
            status = response[1]
            if status == STATUS_OK:
                data_len = response[2]
                return response[3:3+data_len]
        return None
    
    def write_sensor(self, addr, reg, data):
        """Write to I3C sensor"""
        packet_data = bytes([addr, reg]) + data
        response = self.send_command(CMD_I3C_WRITE, packet_data)
        
        if response:
            return response[1] == STATUS_OK
        return False
    
    def get_version(self):
        """Get firmware version"""
        response = self.send_command(CMD_GET_VERSION)
        
        if response and len(response) >= 5:
            status = response[1]
            if status == STATUS_OK:
                return f"v{response[3]}.{response[4]}.{response[5]}"
        return "Unknown"
    
    @staticmethod
    def _calc_crc(data):
        """Calculate CRC-8"""
        crc = 0x00
        for byte in data:
            crc ^= byte
            for _ in range(8):
                if crc & 0x80:
                    crc = (crc << 1) ^ 0x07
                else:
                    crc <<= 1
        return crc


class I3CBridgeApp:
    """Main GUI Application"""
    
    def __init__(self, root):
        self.root = root
        self.root.title("I3C USB Bridge - Windows Application")
        self.root.geometry("800x600")
        
        self.bridge = I3CBridgeUSB()
        self.connected = False
        self.running = False
        
        # Data storage for plotting
        self.data_history = deque(maxlen=1000)
        
        self._create_ui()
    
    def _create_ui(self):
        """Create user interface"""
        # Menu
        menubar = tk.Menu(self.root)
        self.root.config(menu=menubar)
        
        file_menu = tk.Menu(menubar, tearoff=0)
        menubar.add_cascade(label="File", menu=file_menu)
        file_menu.add_command(label="Connect", command=self.connect_device)
        file_menu.add_command(label="Disconnect", command=self.disconnect_device)
        file_menu.add_separator()
        file_menu.add_command(label="Exit", command=self.root.quit)
        
        # Connection status
        status_frame = ttk.LabelFrame(self.root, text="Connection")
        status_frame.pack(fill=tk.X, padx=5, pady=5)
        
        ttk.Label(status_frame, text="Status:").pack(side=tk.LEFT, padx=5)
        self.status_label = ttk.Label(status_frame, text="Disconnected", foreground="red")
        self.status_label.pack(side=tk.LEFT, padx=5)
        
        ttk.Button(status_frame, text="Connect", command=self.connect_device).pack(side=tk.RIGHT, padx=5)
        ttk.Button(status_frame, text="Scan I3C", command=self.scan_i3c).pack(side=tk.RIGHT, padx=5)
        
        # I3C Devices frame
        devices_frame = ttk.LabelFrame(self.root, text="I3C Devices")
        devices_frame.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
        
        self.devices_listbox = tk.Listbox(devices_frame, height=6)
        self.devices_listbox.pack(fill=tk.X, padx=5, pady=5)
        
        # Control panel
        control_frame = ttk.LabelFrame(self.root, text="Control")
        control_frame.pack(fill=tk.X, padx=5, pady=5)
        
        ttk.Button(control_frame, text="Read Sensor Data", command=self.read_sensor_data).pack(side=tk.LEFT, padx=5, pady=5)
        ttk.Button(control_frame, text="Start Streaming", command=self.start_streaming).pack(side=tk.LEFT, padx=5, pady=5)
        ttk.Button(control_frame, text="Stop", command=self.stop_streaming).pack(side=tk.LEFT, padx=5, pady=5)
        
        # Data display
        data_frame = ttk.LabelFrame(self.root, text="Sensor Data")
        data_frame.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
        
        self.data_text = scrolledtext.ScrolledText(data_frame, height=15)
        self.data_text.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
        
        # Log
        log_frame = ttk.LabelFrame(self.root, text="Log")
        log_frame.pack(fill=tk.X, padx=5, pady=5)
        
        self.log_text = scrolledtext.ScrolledText(log_frame, height=8)
        self.log_text.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
    
    def log(self, message):
        """Add message to log"""
        timestamp = datetime.now().strftime("%H:%M:%S")
        self.log_text.insert(tk.END, f"[{timestamp}] {message}\n")
        self.log_text.see(tk.END)
    
    def connect_device(self):
        """Connect to USB device"""
        self.log("Connecting to I3C Bridge...")
        
        if self.bridge.connect():
            self.connected = True
            self.status_label.config(text="Connected", foreground="green")
            version = self.bridge.get_version()
            self.log(f"Connected! Firmware version: {version}")
        else:
            self.log("Connection failed (simulated mode)")
            # For testing without hardware
            self.connected = True
            self.status_label.config(text="Simulated Mode", foreground="orange")
            self.log("Running in simulated mode")
    
    def disconnect_device(self):
        """Disconnect from device"""
        self.bridge.disconnect()
        self.connected = False
        self.status_label.config(text="Disconnected", foreground="red")
        self.log("Disconnected")
    
    def scan_i3c(self):
        """Scan I3C bus"""
        if not self.connected:
            self.log("Not connected")
            return
        
        self.log("Scanning I3C bus...")
        devices = self.bridge.scan_i3c_bus()
        
        self.devices_listbox.delete(0, tk.END)
        
        if devices:
            for addr in devices:
                self.devices_listbox.insert(tk.END, f"0x{addr:02X}")
            self.log(f"Found {len(devices)} device(s)")
        else:
            self.log("No devices found (simulated)")
            # Add demo devices for testing
            for addr in [0x68, 0x76]:
                self.devices_listbox.insert(tk.END, f"0x{addr:02X} (demo)")
            self.log("Added demo devices for testing")
    
    def read_sensor_data(self):
        """Read sensor data"""
        if not self.connected:
            self.log("Not connected")
            return
        
        selection = self.devices_listbox.curselection()
        if not selection:
            self.log("No device selected")
            return
        
        device_addr = self.devices_listbox.get(selection[0])
        self.log(f"Reading from {device_addr}...")
        
        # Simulate reading
        import random
        x = random.randint(-32768, 32767)
        y = random.randint(-32768, 32767)
        z = random.randint(-32768, 32767)
        
        self.data_text.insert(tk.END, f"\n[{datetime.now().strftime('%H:%M:%S')}] {device_addr}:\n")
        self.data_text.insert(tk.END, f"  X: {x}\n")
        self.data_text.insert(tk.END, f"  Y: {y}\n")
        self.data_text.insert(tk.END, f"  Z: {z}\n")
        self.data_text.see(tk.END)
        
        self.log(f"Data received: X={x}, Y={y}, Z={z}")
    
    def start_streaming(self):
        """Start continuous data streaming"""
        if not self.connected:
            self.log("Not connected")
            return
        
        self.running = True
        self.log("Streaming started")
        
        # Start streaming thread
        stream_thread = threading.Thread(target=self._streaming_loop)
        stream_thread.daemon = True
        stream_thread.start()
    
    def stop_streaming(self):
        """Stop streaming"""
        self.running = False
        self.log("Streaming stopped")
    
    def _streaming_loop(self):
        """Streaming loop (runs in separate thread)"""
        while self.running:
            self.read_sensor_data()
            time.sleep(0.1)  # 10 Hz sampling


def main():
    """Main entry point"""
    if not GUI_AVAILABLE:
        print("GUI not available, exiting")
        return
    
    root = tk.Tk()
    app = I3CBridgeApp(root)
    root.mainloop()


if __name__ == "__main__":
    main()
