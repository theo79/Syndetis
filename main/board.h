#pragma once

// The only location for board wiring and OLED module adjustments.
#define BOARD_SDA 32
#define BOARD_SCL 33

// Input hardware. Set BOARD_INPUT to the one you are assembling:
//   INPUT_BUTTONS  three push buttons, UP / DOWN / OK (the original design)
//   INPUT_ENCODER  a rotary encoder module with push switch (KY-040 / HW-040)
// Both use the same three GPIOs and drive the same menus. A build can also
// set it from the compiler command line with -DBOARD_INPUT=1.
#define INPUT_BUTTONS 0
#define INPUT_ENCODER 1
#ifndef BOARD_INPUT
#define BOARD_INPUT INPUT_BUTTONS
#endif

// INPUT_BUTTONS: active LOW, each with an external 10 k pull-up to 3V3.
#define BOARD_UP 36
#define BOARD_DOWN 39
#define BOARD_OK 5
// INPUT_ENCODER: CLK and DT are pulled up to 3V3 by the module's own 10 k
// resistors (GPIO36/39 have no internal pulls); the firmware enables the
// internal pull-up on the push switch.
#define BOARD_ENC_CLK 39
#define BOARD_ENC_DT 36
#define BOARD_ENC_SW 5

// 0 = probe both SH1106 addresses and require exactly one ACK.
// Set to 0x3C or 0x3D only to resolve ambiguity; it is still probed.
#define OLED_ADDRESS 0
#define OLED_ROTATE_180 0
#define OLED_COLUMN_OFFSET 2
#define OLED_I2C_HZ 400000
#define BUTTON_DEBOUNCE_MS 30
#define BUTTON_HOLD_MS 500
#define SPLASH_DURATION_MS 3000
// INPUT_ENCODER only. Set to 1 if clockwise moves the menu up instead of down.
#define ENCODER_REVERSE 0
// Editor pages only: a detent within ENCODER_FAST_MS of the previous one in the
// same direction counts as ENCODER_FAST_STEPS steps.
#define ENCODER_FAST_MS 50
#define ENCODER_FAST_STEPS 5

// WT32-ETH01 onboard LAN8720A and external oscillator (see README sources).
#define BOARD_ETH_PHY_ADDRESS 1
#define BOARD_ETH_MDC 23
#define BOARD_ETH_MDIO 18
#define BOARD_ETH_CLOCK_ENABLE 16
#define BOARD_ETH_CLOCK_INPUT 0
