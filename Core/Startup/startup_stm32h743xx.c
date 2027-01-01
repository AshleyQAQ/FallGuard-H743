#include <stdint.h>
#include "stm32h7xx_hal.h"

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;
extern void __libc_init_array(void);
extern int main(void);

static void Default_Handler(void) {
  while (1) { }
}

void Reset_Handler(void) {
  uint32_t *src = &_sidata;
  for (uint32_t *dst = &_sdata; dst < &_edata; ++dst) {
    *dst = *src++;
  }
  for (uint32_t *dst = &_sbss; dst < &_ebss; ++dst) {
    *dst = 0;
  }
  SystemInit();
  __libc_init_array();
  (void)main();
  while (1) { }
}

void SysTick_Handler(void) {
  HAL_IncTick();
}

/* The peripheral IRQs are deliberately left disabled in this polling build. */
__attribute__((used, section(".isr_vector")))
const uintptr_t vectors[256] = {
  [0] = (uintptr_t)&_estack,
  [1] = (uintptr_t)Reset_Handler,
  [2 ... 14] = (uintptr_t)Default_Handler,
  [15] = (uintptr_t)SysTick_Handler,
  [16 ... 255] = (uintptr_t)Default_Handler,
};
