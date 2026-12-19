#pragma once
#include "runtime.h"
#include <bearssl.h>
#include <monocypher.h>

bool rng_start(void);
void random_bytes(void *dst, size_t len);
void digest(const void *data, size_t len, void *out);
