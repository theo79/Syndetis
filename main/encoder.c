// Rotary encoder input (KY-040 / HW-040). Implements buttons.h in place of
// buttons.c when BOARD_INPUT is INPUT_ENCODER.
#include "buttons.h"
#include "board.h"
#if BOARD_INPUT == INPUT_ENCODER
#include "encoder_logic.h"
#include <stdbool.h>
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"

static encoder_logic_t state;
static encoder_t encoder;
static volatile int detents;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

// On the HW-040, DT drops first when the knob turns clockwise (checked on the
// hardware), so DT is the decoder's leading channel.
static uint8_t read_ab(void)
{
    return (uint8_t)((gpio_get_level(BOARD_ENC_DT) << 1) | gpio_get_level(BOARD_ENC_CLK));
}

static bool read_pressed(void) { return gpio_get_level(BOARD_ENC_SW) == 0; }

// Runs on every CLK/DT edge. The main loop's 10 ms poll is too slow to follow
// quadrature, so detents are counted here and collected by buttons_poll().
// GPIO36/39 can see very short spurious low pulses while Wi-Fi is active; by the
// time the levels are read they have gone, and the decoder scores that as nothing.
static void IRAM_ATTR encoder_isr(void *arg)
{
    (void)arg;
    portENTER_CRITICAL_ISR(&lock);
    detents += encoder_decode(&encoder, read_ab());
    portEXIT_CRITICAL_ISR(&lock);
}

static int take_detents(void)
{
    portENTER_CRITICAL(&lock);
    int count = detents;
    detents = 0;
    portEXIT_CRITICAL(&lock);
    return count;
}

void buttons_require_release(void)
{
    take_detents();
    encoder_logic_reset(&state, read_pressed());
}

void buttons_init(void)
{
    const gpio_config_t rotation = {
        .pin_bit_mask = (1ULL << BOARD_ENC_CLK) | (1ULL << BOARD_ENC_DT),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE, // GPIO36/39 have none; the module supplies them.
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    const gpio_config_t push = {
        .pin_bit_mask = 1ULL << BOARD_ENC_SW,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE, // Most modules leave the SW pull-up unfitted.
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&rotation));
    ESP_ERROR_CHECK(gpio_config(&push));
    encoder.ab = read_ab();
    esp_err_t err = gpio_install_isr_service(0);
    if (err != ESP_ERR_INVALID_STATE) ESP_ERROR_CHECK(err); // Already installed is fine.
    ESP_ERROR_CHECK(gpio_isr_handler_add(BOARD_ENC_CLK, encoder_isr, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(BOARD_ENC_DT, encoder_isr, NULL));
    buttons_require_release();
}

uint8_t buttons_poll(int64_t now_ms)
{
    return encoder_logic_update(&state, read_pressed(), take_detents(), now_ms);
}

// The UI enables this on editor pages: clockwise becomes UP (increase) and fast
// turns add *_REPEAT steps, standing in for a held button's auto-repeat.
void buttons_set_repeat(bool enabled) { state.editing = enabled; }
#endif
