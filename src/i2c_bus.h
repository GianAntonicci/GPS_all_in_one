#pragma once
// Mutex do barramento I2C compartilhado (OLED 0x3C, DS3231 0x68, ICM-20948 0x68/0x69, BME280 0x76/0x77).
#include <cstdint>

void i2cBusInit();  // chamar no setup() antes de qualquer usuário do I2C
void i2cBusScan();  // faz varredura I2C no boot e registra dispositivos encontrados no log
bool i2cProbeAddr(uint8_t addr);
bool i2cReadReg8(uint8_t addr, uint8_t reg, uint8_t& val);
void i2cLock();
void i2cUnlock();
