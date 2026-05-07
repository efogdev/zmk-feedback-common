#include <zephyr/kernel.h>
#include <zephyr/init.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

#include <zmk/feedback_common/feedback_gpio.h>

#define DT_DRV_COMPAT zmk_feedback_common

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static const struct gpio_dt_spec m_fb       = GPIO_DT_SPEC_INST_GET_OR(0, feedback_gpios,       {.port = NULL});
static const struct gpio_dt_spec m_fb_extra = GPIO_DT_SPEC_INST_GET_OR(0, feedback_extra_gpios, {.port = NULL});

static struct k_work_delayable m_off_work;
static struct k_work_delayable m_pattern_work;
static const int *m_wrap_pattern;
static uint8_t m_wrap_pattern_len;
static uint8_t m_current_pattern_index;
static int m_previous_fb_extra_state;
static bool m_pattern_active;
static bool m_is_lit;

static void fbc_off_work_handler(struct k_work *work) {
    ARG_UNUSED(work);

    if (m_pattern_active) {
        if (m_fb.port != NULL) {
            gpio_pin_set_dt(&m_fb, 0);
        }
        return;
    }

    if (m_fb_extra.port != NULL) {
        gpio_pin_set_dt(&m_fb_extra, m_previous_fb_extra_state);
    }
    if (m_fb.port != NULL) {
        gpio_pin_set_dt(&m_fb, 0);
    }
    m_is_lit = false;
}

static void fbc_pattern_work_handler(struct k_work *work) {
    ARG_UNUSED(work);

    if (!m_pattern_active) {
        return;
    }

    if (m_current_pattern_index >= m_wrap_pattern_len) {
        m_pattern_active = false;
        if (m_fb_extra.port != NULL) {
            gpio_pin_set_dt(&m_fb_extra, m_previous_fb_extra_state);
        }
        if (m_fb.port != NULL) {
            gpio_pin_set_dt(&m_fb, 0);
        }
        m_is_lit = false;
        return;
    }

    const int duration = m_wrap_pattern[m_current_pattern_index];
    const int pin_state = (m_current_pattern_index % 2 == 1) ? 0 : 1;
    if (m_fb.port != NULL) {
        gpio_pin_set_dt(&m_fb, pin_state);
    }

    m_current_pattern_index++;
    k_work_reschedule(&m_pattern_work, K_MSEC(duration));
}

static int fbc_init(void) {
    if (m_fb.port != NULL) {
        gpio_pin_configure_dt(&m_fb, GPIO_OUTPUT);
    }
    if (m_fb_extra.port != NULL) {
        gpio_pin_configure_dt(&m_fb_extra, GPIO_OUTPUT);
    }
    k_work_init_delayable(&m_off_work, fbc_off_work_handler);
    k_work_init_delayable(&m_pattern_work, fbc_pattern_work_handler);
    return 0;
}

SYS_INIT(fbc_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);

int fbc_trigger(uint32_t duration_ms) {
    if (m_fb.port == NULL || duration_ms == 0) {
        return 0;
    }

    if (m_fb_extra.port != NULL) {
        m_previous_fb_extra_state = gpio_pin_get_dt(&m_fb_extra);
        gpio_pin_set_dt(&m_fb_extra, 1);
    }

    m_pattern_active = false;
    if (gpio_pin_set_dt(&m_fb, 1) == 0) {
        m_is_lit = true;
        k_work_reschedule(&m_off_work, K_MSEC(duration_ms));
        return 0;
    }
    return -EIO;
}

int fbc_trigger_pattern(const int *pattern, uint8_t pattern_len) {
    if (m_fb.port == NULL || pattern == NULL || pattern_len == 0) {
        return 0;
    }

    if (m_fb_extra.port != NULL) {
        m_previous_fb_extra_state = gpio_pin_get_dt(&m_fb_extra);
        gpio_pin_set_dt(&m_fb_extra, 1);
    }

    m_wrap_pattern = pattern;
    m_wrap_pattern_len = pattern_len;
    m_pattern_active = true;
    m_current_pattern_index = 0;
    if (gpio_pin_set_dt(&m_fb, 1) == 0) {
        m_is_lit = true;
        m_current_pattern_index = 1;
        k_work_reschedule(&m_pattern_work, K_MSEC(pattern[0]));
        return 0;
    }
    m_pattern_active = false;
    return -EIO;
}

bool fbc_is_active(void) {
    return m_is_lit;
}

#else /* !DT_HAS_COMPAT_STATUS_OKAY */

int fbc_trigger(uint32_t duration_ms) { ARG_UNUSED(duration_ms); return 0; }
int fbc_trigger_pattern(const int *p, uint8_t l) { ARG_UNUSED(p); ARG_UNUSED(l); return 0; }
bool fbc_is_active(void) { return false; }

#endif /* DT_HAS_COMPAT_STATUS_OKAY */
