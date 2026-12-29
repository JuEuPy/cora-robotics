#include "njwTest.h"
#include "gpio.h"
#include "stm32f4xx_hal.h"

void TestLed(void)
{
    HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_13);
    HAL_Delay(500);
}