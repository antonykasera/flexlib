/**
 * @file cost.h
 * @brief The functions cost.c and cost.cpp both define
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef COST_H
#define COST_H

#include "fu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

bool ring_put(uint8_t b);
bool ring_get(uint8_t *b);
size_t ring_write(const void *src, size_t n);
size_t ring_used(void);
bool queue_push(const uint32_t *e);
bool queue_pop(uint32_t *e);

#ifdef __cplusplus
}
#endif

#endif /* COST_H */
