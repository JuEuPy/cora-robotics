#ifndef PCA9685_H
#define PCA9685_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"

/* 통신 연결과 PWM 주파수 설정 */
bool InitPca9685(
    I2C_HandleTypeDef *i2cHandle,
    uint8_t address,
    uint16_t frequencyHz
);

/* 특정 채널의 PWM 펄스 폭 설정. 0 us는 신호 중단(전원 차단 아님). */
bool SetPca9685PulseUs(
    uint8_t channel,
    uint16_t pulseUs
);

#endif