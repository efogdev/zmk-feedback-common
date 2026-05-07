#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#if IS_ENABLED(CONFIG_ZMK_FEEDBACK_COMMON)

int fbc_trigger(uint32_t duration_ms);
int fbc_trigger_pattern(const int *pattern, uint8_t pattern_len);
bool fbc_is_active(void);

#else /* !CONFIG_ZMK_FEEDBACK_COMMON */

static inline int fbc_trigger(uint32_t duration_ms) {
    ARG_UNUSED(duration_ms);
    return 0;
}

static inline int fbc_trigger_pattern(const int *pattern, uint8_t pattern_len) {
    ARG_UNUSED(pattern); ARG_UNUSED(pattern_len);
    return 0;
}

static inline bool fbc_is_active(void) { return false; }

#endif /* CONFIG_ZMK_FEEDBACK_COMMON */
