/**
 * @file cost.c
 * @brief The calls cost.cpp makes, written in C on the C++ objects' layout
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cost.h"

static struct {
  FU_Ring r;
  uint8_t buf[64];
} ring;
static struct {
  FU_Queue q;
  uint32_t buf[16];
} queue;

bool ring_put(uint8_t b) { return fu_ring_put(&ring.r, b); }
bool ring_get(uint8_t *b) { return fu_ring_get(&ring.r, b); }
size_t ring_write(const void *src, size_t n) {
  return fu_ring_write(&ring.r, src, n);
}
size_t ring_used(void) { return fu_ring_used(&ring.r); }
bool queue_push(const uint32_t *e) { return fu_queue_push(&queue.q, e); }
bool queue_pop(uint32_t *e) { return fu_queue_pop(&queue.q, e); }
