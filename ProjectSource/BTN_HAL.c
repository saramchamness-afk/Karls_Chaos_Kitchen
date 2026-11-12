/****************************************************************************
 Module
     BTN_HAL.c
 Description
     Source file for reading button inputs
*****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h>
#include <stdint.h>
#include "BTN_HAL.h"

/*----------------------------- Module Defines ----------------------------*/
// iterations of the busy-wait used to hold the latch level

/*---------------------------- Module Functions ---------------------------*/

/*---------------------------- Module Variables ---------------------------*/
// these are the button input pin ports indexed by the Button_Pin_t value
static volatile uint32_t * const ButtonInputPinRegisters[] = {
  &PORTB,
  &PORTB,
  &PORTB,
  &PORTB
};

// bit masks for reading the button input pins from the port
static const uint32_t ButtonInputPinMasks[] = {
  1<<5,
  1<<9,
  1<<11,
  1<<8
};

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
    ReadButtonInputPin

 Description
   Reads the PIC pin wired to the button passed into the function. Returns 1
   for high, 0 for low
****************************************************************************/
bool ReadButtonInputPin(Button_t WhichButton)
{
  bool ReturnVal;

  if ((*ButtonInputPinRegisters[WhichButton] & ButtonInputPinMasks[WhichButton]) != 0)
  {
    ReturnVal = true;
  }
  else
  {
    ReturnVal = false;
  }
  return ReturnVal;
}

/****************************************************************************
 Function
    ReadButtonInputPin

 Description
   Reads the PIC pin wired to the button passed into the function. Returns 1
   for high, 0 for low
****************************************************************************/
bool ConfigureButtonInputPin(Button_t WhichButton)
{
    TRISBSET = ButtonInputPinMasks[WhichButton]; // set the TRIS bit to make it an iutput
  return true;
}

//*********************************
// private functions
//*********************************
