#ifndef __PROTOCOL_H
#define __PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

/* Function declarations */
void protocol_init(void);
void protocol_process(void);
void protocol_execute(uint8_t *cmd, uint32_t len);

/* Command handlers */
void handle_i3c_write(uint8_t *data, uint8_t len);
void handle_i3c_read(uint8_t *data, uint8_t len);
void handle_i3c_scan(void);
void handle_i3c_config(uint8_t *data, uint8_t len);
void handle_device_reset(void);
void handle_get_version(void);

/* Response functions */
void protocol_send_response(uint8_t cmd, uint8_t status, uint8_t *data, uint8_t len);
void protocol_send_error(uint8_t error_code, const char *msg);

/* CRC function */
uint8_t protocol_calc_crc(uint8_t *data, uint8_t len);

/* USB functions (implemented elsewhere) */
uint32_t usb_get_rx_count(void);
void usb_read(uint8_t *buffer, uint32_t size);
void usb_write(uint8_t *buffer, uint32_t size);

#endif /* __PROTOCOL_H */
