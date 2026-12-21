#pragma once
#include <stdint.h>
#include <zephyr/kernel.h>

struct sample {
    uint32_t seq;
    int32_t value;
};

void sampler_start(void);
int sampler_get(struct sample *out, k_timeout_t timeout);
