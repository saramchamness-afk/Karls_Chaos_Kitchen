#ifndef LED_HAL_H
#define LED_HAL_H

#include <stdbool.h>
#include <stdint.h>
#include "PIC32_SPI_HAL.h"   // provides SPI_PinMap_t and SPI_Device_t

// LEDs on the shift register chain. The value of each entry is the bit
// position in the 16-bit word shifted out to the register(s).
typedef enum {
  TOPPING_STATION = 0,
  COOKING_STATION,
  YES_CHEF_STATION,
  WELCOME_BTN,
  RED_TOP_BTN,
  YEL_TOP_BTN,
  GRN_TOP_BTN,
  COOKING_POS_1,
  COOKING_POS_2,
  COOKING_POS_3,
  COOKING_POS_4,
  COOKING_POS_5,
  NUM_SHIFTREG_LEDS        // sentinel: number of LEDs, keep last
} ShiftReg_LED_t;

/****************************************************************************
 Function
    LatchPin_Config

 Parameters
   SPI_PinMap_t: Which I/O pin to be configured as the shift register latch

 Returns
   bool: true if the pin represents a legal I/O pin; otherwise, false

 Description
   Configures the pin as a digital output, driven low, to be used as the
   shift register latch. Must be called before LED_ON / LED_OFF.
   Avoid pins already used by SPI1 (SCK1 = RB14, the SDO pin) or other
   peripherals.

 Example
   LatchPin_Config(SPI_RPB3);
****************************************************************************/
bool LatchPin_Config(SPI_PinMap_t WhichPin);

/****************************************************************************
 Function
    LED_ON

 Parameters
   ShiftReg_LED_t: Which LED to turn on

 Returns
   bool: true if the LED is legal and the latch pin has been configured;
         otherwise, false

 Description
   Sets the LED's bit in the LED state, shifts the full state out over SPI1
   and pulses the latch so the outputs update. Blocking.
   NOTE: SPI1 must be configured for 16-bit transfers.
****************************************************************************/
bool LED_ON(ShiftReg_LED_t WhichLED);

/****************************************************************************
 Function
    LED_OFF

 Parameters
   ShiftReg_LED_t: Which LED to turn off

 Returns
   bool: true if the LED is legal and the latch pin has been configured;
         otherwise, false

 Description
   Clears the LED's bit in the LED state, shifts the full state out over SPI1
   and pulses the latch so the outputs update. Blocking.
   NOTE: SPI1 must be configured for 16-bit transfers.
****************************************************************************/
bool LED_OFF(ShiftReg_LED_t WhichLED);

#endif // LED_HAL_H
