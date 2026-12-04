/**
 * @file port.c
 * @brief Bench board: FPU, 250 MHz from the 8 MHz crystal, ICACHE, cold flush
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "bench.h"
#include "bench_port.h"
#include "board.h"

#define CPACR_CP10_CP11 ((3UL << 20) | (3UL << 22))
#define VOS0 3U
#define PLLSRC_HSE 3U
#define PLL_REF_4_8MHZ 2U
#define PLL_M 2U
#define PLL_N 125U
#define PLL_P 2U
#define SW_PLL1 3U
#define FLASH_WS 5U
#define WRHIGHFREQ_250MHZ 2U

static void icache_wait(void) {
  while ((ICACHE->SR & ICACHE_SR_BUSYF) != 0U) {
  }
}

void SystemInit(void) {
  SCB->CPACR |= CPACR_CP10_CP11;
  __DSB();
  __ISB();
  icache_wait();
  ICACHE->CR |= ICACHE_CR_EN;
}

void bench_port_init(void) {
  RCC->CR |= RCC_CR_HSEON;
  while ((RCC->CR & RCC_CR_HSERDY) == 0U) {
  }
  PWR->VOSCR = VOS0 << PWR_VOSCR_VOS_Pos;
  while ((PWR->VOSSR & PWR_VOSSR_VOSRDY) == 0U) {
  }

  RCC->PLL1CFGR = (PLLSRC_HSE << RCC_PLL1CFGR_PLL1SRC_Pos) |
                  (PLL_REF_4_8MHZ << RCC_PLL1CFGR_PLL1RGE_Pos) |
                  (PLL_M << RCC_PLL1CFGR_PLL1M_Pos) | RCC_PLL1CFGR_PLL1PEN;
  RCC->PLL1DIVR = ((PLL_N - 1U) << RCC_PLL1DIVR_PLL1N_Pos) |
                  ((PLL_P - 1U) << RCC_PLL1DIVR_PLL1P_Pos) |
                  (1U << RCC_PLL1DIVR_PLL1Q_Pos) |
                  (1U << RCC_PLL1DIVR_PLL1R_Pos);
  RCC->CR |= RCC_CR_PLL1ON;
  while ((RCC->CR & RCC_CR_PLL1RDY) == 0U) {
  }

  FLASH->ACR = (FLASH_WS << FLASH_ACR_LATENCY_Pos) |
               (WRHIGHFREQ_250MHZ << FLASH_ACR_WRHIGHFREQ_Pos) |
               FLASH_ACR_PRFTEN;
  while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_WS) {
  }
  RCC->CFGR1 = (RCC->CFGR1 & ~RCC_CFGR1_SW) | (SW_PLL1 << RCC_CFGR1_SW_Pos);
  while ((RCC->CFGR1 & RCC_CFGR1_SWS) != (SW_PLL1 << RCC_CFGR1_SWS_Pos)) {
  }
}

void bench_port_describe(void) {
  uint32_t acr = FLASH->ACR;
  bench_print(", rev ");
  bench_print_hex32(DBGMCU->IDCODE >> DBGMCU_IDCODE_REV_ID_Pos);
  bench_print(", flash ");
  bench_print_u32(acr & FLASH_ACR_LATENCY);
  bench_print((acr & FLASH_ACR_PRFTEN) != 0U ? " WS, prefetch on"
                                             : " WS, prefetch off");
  bench_print((ICACHE->CR & ICACHE_CR_EN) != 0U ? ", ICACHE on\r\n"
                                                : ", ICACHE off\r\n");
}

void bench_port_extra(void) {}

void bench_cold_flush(void) {
  ICACHE->CR |= ICACHE_CR_CACHEINV;
  icache_wait();
}
