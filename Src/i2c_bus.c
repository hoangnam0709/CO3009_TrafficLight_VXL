#include "i2c_bus.h"
extern I2C_HandleTypeDef hi2c1;

/* Dich trai 1 bit (<< 1) theo yeu cau cua thu vien HAL STM32 */
uint8_t i2c_bus_probe(uint8_t addr) {
    return (HAL_I2C_IsDeviceReady(&hi2c1, addr << 1, 3, 100) == HAL_OK) ? I2C_BUS_OK : I2C_BUS_ERR;
}

uint8_t i2c_bus_probe_fast(uint8_t addr) {
    return (HAL_I2C_IsDeviceReady(&hi2c1, addr << 1, 1, 20) == HAL_OK) ? I2C_BUS_OK : I2C_BUS_ERR;
}

uint8_t i2c_bus_write(uint8_t addr, const uint8_t *buf, uint16_t len, uint32_t timeout) {
    return (HAL_I2C_Master_Transmit(&hi2c1, addr << 1, (uint8_t *)buf, len, timeout) == HAL_OK) ? I2C_BUS_OK : I2C_BUS_ERR;
}

uint8_t i2c_bus_read(uint8_t addr, uint8_t *buf, uint16_t len, uint32_t timeout) {
    return (HAL_I2C_Master_Receive(&hi2c1, addr << 1, buf, len, timeout) == HAL_OK) ? I2C_BUS_OK : I2C_BUS_ERR;
}
