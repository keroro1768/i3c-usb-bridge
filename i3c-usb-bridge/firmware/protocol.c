/**
 * USB-I3C Protocol Handler
 * 
 * Command Format: [CMD:1][LEN:1][DATA:Len][CRC:1]
 * Response Format: [RESP:1][STATUS:1][LEN:1][DATA:Len][CRC:1]
 */

#include "protocol.h"
#include "i3c.h"
#include <string.h>

/* Command definitions */
#define CMD_I3C_WRITE      0x01
#define CMD_I3C_READ       0x02
#define CMD_I3C_SCAN      0x03
#define CMD_I3C_CONFIG     0x04
#define CMD_DEVICE_RESET   0x05
#define CMD_GET_VERSION    0x06

/* Status codes */
#define STATUS_OK          0x00
#define STATUS_ERROR       0x01
#define STATUS_BUSY        0x02
#define STATUS_TIMEOUT     0x03

/* Protocol buffers */
static uint8_t cmd_buffer[512];
static uint8_t resp_buffer[512];

/* I3C device list */
extern i3c_device_t i3c_devices[I3C_MAX_DEVICES];
extern uint8_t i3c_device_count;

/**
 * Initialize protocol handler
 */
void protocol_init(void) {
    memset(cmd_buffer, 0, sizeof(cmd_buffer));
    memset(resp_buffer, 0, sizeof(resp_buffer));
}

/**
 * Process incoming USB command
 */
void protocol_process(void) {
    // Check if data received from USB
    uint32_t rx_size = usb_get_rx_count();
    if (rx_size == 0) {
        return;
    }
    
    // Read data from USB
    usb_read(cmd_buffer, rx_size);
    
    // Parse and execute command
    protocol_execute(cmd_buffer, rx_size);
}

/**
 * Execute command and generate response
 */
void protocol_execute(uint8_t *cmd, uint32_t len) {
    if (len < 3) {
        protocol_send_error(STATUS_ERROR, "Invalid command length");
        return;
    }
    
    uint8_t cmd_code = cmd[0];
    uint8_t data_len = cmd[1];
    uint8_t *data = &cmd[2];
    
    // Verify CRC (simple checksum for now)
    uint8_t calc_crc = protocol_calc_crc(cmd, len - 1);
    if (calc_crc != cmd[len - 1]) {
        protocol_send_error(STATUS_ERROR, "CRC error");
        return;
    }
    
    // Execute command
    switch (cmd_code) {
        case CMD_I3C_WRITE:
            handle_i3c_write(data, data_len);
            break;
            
        case CMD_I3C_READ:
            handle_i3c_read(data, data_len);
            break;
            
        case CMD_I3C_SCAN:
            handle_i3c_scan();
            break;
            
        case CMD_I3C_CONFIG:
            handle_i3c_config(data, data_len);
            break;
            
        case CMD_DEVICE_RESET:
            handle_device_reset();
            break;
            
        case CMD_GET_VERSION:
            handle_get_version();
            break;
            
        default:
            protocol_send_error(STATUS_ERROR, "Unknown command");
            break;
    }
}

/**
 * Handle I3C write command
 * Data format: [I3C_ADDR:1][REG:1][DATA:Len]
 */
void handle_i3c_write(uint8_t *data, uint8_t len) {
    if (len < 3) {
        protocol_send_error(STATUS_ERROR, "Invalid write parameters");
        return;
    }
    
    uint8_t i3c_addr = data[0];
    uint8_t reg = data[1];
    uint8_t *write_data = &data[2];
    uint8_t data_len = len - 2;
    
    int result = i3c_write(i3c_addr, reg, write_data, data_len);
    
    if (result == 0) {
        protocol_send_response(CMD_I3C_WRITE, STATUS_OK, NULL, 0);
    } else {
        protocol_send_error(STATUS_ERROR, "I3C write failed");
    }
}

/**
 * Handle I3C read command
 * Data format: [I3C_ADDR:1][REG:1][LEN:1]
 */
void handle_i3c_read(uint8_t *data, uint8_t len) {
    if (len < 3) {
        protocol_send_error(STATUS_ERROR, "Invalid read parameters");
        return;
    }
    
    uint8_t i3c_addr = data[0];
    uint8_t reg = data[1];
    uint8_t read_len = data[2];
    
    uint8_t read_data[256];
    int result = i3c_read(i3c_addr, reg, read_data, read_len);
    
    if (result == 0) {
        protocol_send_response(CMD_I3C_READ, STATUS_OK, read_data, read_len);
    } else {
        protocol_send_error(STATUS_ERROR, "I3C read failed");
    }
}

/**
 * Handle I3C bus scan
 */
void handle_i3c_scan(void) {
    // Scan I3C bus for devices
    i3c_scan_bus();
    
    // Send device list
    uint8_t device_list[I3C_MAX_DEVICES];
    for (int i = 0; i < i3c_device_count; i++) {
        device_list[i] = i3c_devices[i].dynamic_addr;
    }
    
    protocol_send_response(CMD_I3C_SCAN, STATUS_OK, device_list, i3c_device_count);
}

/**
 * Handle I3C configuration
 */
void handle_i3c_config(uint8_t *data, uint8_t len) {
    if (len < 2) {
        protocol_send_error(STATUS_ERROR, "Invalid config parameters");
        return;
    }
    
    uint8_t config_type = data[0];
    uint8_t config_value = data[1];
    
    int result = i3c_config(config_type, config_value);
    
    if (result == 0) {
        protocol_send_response(CMD_I3C_CONFIG, STATUS_OK, NULL, 0);
    } else {
        protocol_send_error(STATUS_ERROR, "I3C config failed");
    }
}

/**
 * Handle device reset
 */
void handle_device_reset(void) {
    protocol_send_response(CMD_DEVICE_RESET, STATUS_OK, NULL, 0);
    
    // Delay then reset
    HAL_Delay(100);
    NVIC_SystemReset();
}

/**
 * Handle get version command
 */
void handle_get_version(void) {
    uint8_t version[4] = {
        1,  // Major
        0,  // Minor
        0,  // Patch
        0   // Build
    };
    
    protocol_send_response(CMD_GET_VERSION, STATUS_OK, version, 4);
}

/**
 * Send successful response
 */
void protocol_send_response(uint8_t cmd, uint8_t status, uint8_t *data, uint8_t len) {
    resp_buffer[0] = 0x80 | cmd;  // Response code
    resp_buffer[1] = status;
    resp_buffer[2] = len;
    
    if (data && len > 0) {
        memcpy(&resp_buffer[3], data, len);
    }
    
    uint32_t total_len = 3 + len;
    resp_buffer[total_len] = protocol_calc_crc(resp_buffer, total_len);
    
    usb_write(resp_buffer, total_len + 1);
}

/**
 * Send error response
 */
void protocol_send_error(uint8_t error_code, const char *msg) {
    (void)msg;  // Could log this
    
    resp_buffer[0] = 0xFF;  // Error response
    resp_buffer[1] = error_code;
    resp_buffer[2] = 0;
    
    uint32_t total_len = 3;
    resp_buffer[total_len] = protocol_calc_crc(resp_buffer, total_len);
    
    usb_write(resp_buffer, total_len + 1);
}

/**
 * Calculate CRC-8
 */
uint8_t protocol_calc_crc(uint8_t *data, uint8_t len) {
    uint8_t crc = 0x00;
    
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07;
            } else {
                crc <<= 1;
            }
        }
    }
    
    return crc;
}
