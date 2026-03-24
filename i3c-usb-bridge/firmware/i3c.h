#ifndef __I3C_H
#define __I3C_H

#include "main.h"
#include <stdint.h>

#define I3C_MAX_DEVICES 8

/* I3C device structure */
typedef struct {
    uint8_t dynamic_addr;
    uint8_t static_addr;
    uint16_t vendor_id;
    uint16_t product_id;
    uint8_t caps;
} i3c_device_t;

/* Function declarations */
void i3c_init(void);
int i3c_write(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t len);
int i3c_read(uint8_t addr, uint8_t reg, uint8_t *data, uint8_t len);
void i3c_scan_bus(void);
int i3c_config(uint8_t config_type, uint8_t config_value);
void i3c_process(void);

/* External variables */
extern i3c_device_t i3c_devices[I3C_MAX_DEVICES];
extern uint8_t i3c_device_count;

#endif /* __I3C_H */
