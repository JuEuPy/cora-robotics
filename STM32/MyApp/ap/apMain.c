#include "apMain.h"
#include "njwTest.h"
#include <stdint.h>


void apInit(void) 
{
}

void apMain(void) {
  uint32_t current_tick = 0;
  uint32_t tick_1000 = 0;
  uint32_t tick_100 = 0;
  uint32_t tick_2000 = 0;
  while (1) 
  {
    // 예시
    TestLed();
    // current_tick = HAL_GetTick();

    // if (current_tick - tick_100 >= 100) 
    // {

    // }
    // if (current_tick - tick_1000 >= 1000) 
    // {

    // }
    // if (current_tick - tick_2000 >= 2000) 
    // {

    // }
  }
}