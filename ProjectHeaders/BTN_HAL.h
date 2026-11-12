#ifndef BTN_HAL_H
#define BTN_HAL_H

#include <stdbool.h>
#include <stdint.h>

// BTN names. enum allows them to be passed into the lookup table to 
// read from the port to detect whether the button is pressed.
typedef enum {
  WELCOME =0,
  RED,
  YEL,
  GRN
} Button_t;

// definitions
#define PIN_HI 1
#define PIN_LO 0

/****************************************************************************
 Function
    ReadButtonInputPin

 Parameters
   Button_Pin_t: the pin corresponding to the button

 Returns
   bool: true if the pin is high, false otherwise

 Description

 Example
   ReadButtonInputPin(WELCOME);
****************************************************************************/
bool ReadButtonInputPin(Button_t WhichButton);

/****************************************************************************
 Function
    ConfigureButtonInputPin

 Parameters
   SPI_PinMap_t: the pin to be configured as an input

 Returns
   bool: true if the pin is legal

 Description

 Example
   ConfigureButtonInputPin(SPI_RPB7);
****************************************************************************/
bool ConfigureButtonInputPin(Button_t WhichPin);

#endif // BTN_HAL_H
