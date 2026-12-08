/**
 * @file cxx_main.cpp
 * @brief Calls the C libraries from C++
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "headers.h"
#include <stdio.h>

// A function declared without C linkage leaves an undefined reference here.
#define FX_CXX_FN(f) reinterpret_cast<void (*)()>(&f),
extern void (*const cxx_fns[])();
void (*const cxx_fns[])() = {
#include "fns.inc"
};

int main() {
  const char text[] = "123456789";
  const uint32_t crc = fu_crc32(FU_CRC32_INIT, text, sizeof text - 1U);
  const fm_q15 root = fm_sqrt_q15(8192);
  printf("C++: %u functions, crc32 %08lx, sqrt(0.25) %d\n",
         static_cast<unsigned>(sizeof cxx_fns / sizeof cxx_fns[0]),
         static_cast<unsigned long>(crc), root);
  return crc == 0xCBF43926U && root == 16384 ? 0 : 1;
}
