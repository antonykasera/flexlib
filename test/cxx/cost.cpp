/**
 * @file cost.cpp
 * @brief cost.c's calls made through the C++ classes, compared per function
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cost.h"
#include "flexlib/flexlib.hpp"

static flexlib::utils::Ring<64> ring;
static flexlib::utils::Queue<uint32_t, 16> queue;

bool ring_put(uint8_t b) { return ring.put(b); }
bool ring_get(uint8_t *b) { return ring.get(*b); }
size_t ring_write(const void *src, size_t n) { return ring.write(src, n); }
size_t ring_used(void) { return ring.used(); }
bool queue_push(const uint32_t *e) { return queue.push(*e); }
bool queue_pop(uint32_t *e) { return queue.pop(*e); }
