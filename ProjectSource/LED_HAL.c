/****************************************************************************
 Module
     LED_HAL.c
 Description
     Source file for the Shift Register/LED Hardware Abstraction Layer.
     LED state is shifted out over SPI1 (no SS line); a GPIO latch pin is
     pulsed afterwards to transfer the shifted data to the outputs.
*****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h>
#include <stdint.h>
#include "LED_HAL.h"
#include "PIC32_SPI_HAL.h"

/*----------------------------- Module Defines ----------------------------*/
// iterations of the busy-wait used to hold the latch level
#define LATCH_DELAY_COUNT 10

/*---------------------------- Module Functions ---------------------------*/
static bool isLatchPinLegal(SPI_PinMap_t WhichPin);
static bool is_LED_Legal(ShiftReg_LED_t WhichLED);
static void writeLEDState(void);
static void latch_hi(void);
static void latch_lo(void);

/*---------------------------- Module Variables ---------------------------*/
static uint16_t LED_state = 0;
static SPI_PinMap_t Latch_Pin = SPI_NO_PIN;   // not configured yet

// these are the output mapping registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const outputMapRegisters[] = { &RPA0R, &RPA1R,
                      &RPA2R, &RPA3R, &RPA4R,
                      &RPB0R, &RPB1R, &RPB2R, &RPB3R, &RPB4R, &RPB5R,
                      &RPB6R, &RPB7R, &RPB8R, &RPB9R, &RPB10R, &RPB11R, &RPB12R,
                      &RPB13R, &RPB14R, &RPB15R
};

// these are the TRISxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrTRISRegisters[] = { &TRISACLR, &TRISACLR,
            &TRISACLR, &TRISACLR, &TRISACLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR
};

// these are the ANSELxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrANSELRegisters[] = { &ANSELACLR, &ANSELACLR,
         &ANSELACLR, &ANSELACLR, &ANSELACLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR
};

// these are the LATxSET registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const setLATRegisters[] = { &LATASET, &LATASET,
            &LATASET, &LATASET, &LATASET,
            &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET,
            &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET,
            &LATBSET, &LATBSET, &LATBSET, &LATBSET
};

// these are the LATxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrLATRegisters[] = { &LATACLR, &LATACLR,
            &LATACLR, &LATACLR, &LATACLR,
            &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR,
            &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR,
            &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR
};

// these are the bit positions indexed by the SPI_PinMap_t value
static uint32_t const mapPinMap2BitPosn[] = { 1<<0, 1<<1,
         1<<2, 1<<3, 1<<4,
         1<<0, 1<<1, 1<<2, 1<<3, 1<<4, 1<<5,
         1<<6, 1<<7, 1<<8, 1<<9, 1<<10, 1<<11,
         1<<12, 1<<13, 1<<14, 1<<15
};

// bit in LED_state for each LED, indexed by ShiftReg_LED_t
static uint16_t const LED_masks[NUM_SHIFTREG_LEDS] = { 1<<0, 1<<1, 1<<2,
                              1<<3, 1<<4, 1<<5,
                              1<<6, 1<<7, 1<<8,
                              1<<9, 1<<10, 1<<11
};

/*------------------------------ Module Code ------------------------------*/

/****************************************************************************
 Function
    LatchPin_Config

 Description
   Call when configuring SPI. Configures an I/O pin as a digital output,
   driven low, to be used for the shift register latch.
****************************************************************************/
bool LatchPin_Config(SPI_PinMap_t WhichPin)
{
  bool ReturnVal = true;

  // Make sure that we have a legal pin
  if (false == isLatchPinLegal(WhichPin))
  {
    ReturnVal = false;
  }else // Legal pin so set it up
  {
    *outputMapRegisters[WhichPin] = 0;   // make sure no peripheral owns the pin
    *clrLATRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];   // latch idles low
    *clrANSELRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin]; // digital (ANSEL = 0)
    *clrTRISRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];  // output (TRIS = 0)
    Latch_Pin = WhichPin;
  }
  return ReturnVal;
}

/****************************************************************************
 Function
    LED_ON

 Description
   Turns on the selected LED
****************************************************************************/
bool LED_ON(ShiftReg_LED_t WhichLED)
{
  bool ReturnVal = true;

  // return false if LED not legal or latch not configured
  if (!is_LED_Legal(WhichLED) || (SPI_NO_PIN == Latch_Pin)){
    ReturnVal = false;
  }
  // else set the bit and push the new state out
  else{
    LED_state |= LED_masks[WhichLED];
    writeLEDState();
  }
  return ReturnVal;
}

/****************************************************************************
 Function
    LED_OFF

 Description
   Turns off the selected LED
****************************************************************************/
bool LED_OFF(ShiftReg_LED_t WhichLED)
{
  bool ReturnVal = true;

  // return false if LED not legal or latch not configured
  if (!is_LED_Legal(WhichLED) || (SPI_NO_PIN == Latch_Pin)){
    ReturnVal = false;
  }
  // else clear the bit and push the new state out
  else{
    LED_state &= (uint16_t)~LED_masks[WhichLED];
    writeLEDState();
  }
  return ReturnVal;
}

//*********************************
// private functions
//*********************************

/****************************************************************************
 Function
    writeLEDState

 Description
   Shifts LED_state out over SPI1 (blocking), then pulses the latch so the
   shift register outputs update.
****************************************************************************/
static void writeLEDState(void)
{
  latch_lo();
  SPIOperate_SPI1_Send16Wait(SPI_DEVICE_NONE, LED_state);
  latch_hi();   // rising edge transfers shifted data to the outputs
  latch_lo();
}

/****************************************************************************
 Function
    is_LED_Legal

 Description
   Checks that the requested LED is within the ShiftReg_LED_t range.
****************************************************************************/
static bool is_LED_Legal(ShiftReg_LED_t WhichLED)
{
  return ((unsigned)WhichLED < (unsigned)NUM_SHIFTREG_LEDS);
}

/****************************************************************************
 Function
    isLatchPinLegal

 Description
   The latch is a plain GPIO, so any mapped pin from RA0 to RB15 is legal.
   SPI_NO_PIN (or anything out of range) is rejected.
****************************************************************************/
static bool isLatchPinLegal(SPI_PinMap_t WhichPin)
{
  return ((unsigned)WhichPin < (unsigned)SPI_NO_PIN);
}

/****************************************************************************
 Function
    latch_hi

 Description
   Sets the latch line for the shift register high, then delays
****************************************************************************/
static void latch_hi(void)
{
  volatile int index;
  *setLATRegisters[Latch_Pin] = mapPinMap2BitPosn[Latch_Pin];
  for(index = 0; index < LATCH_DELAY_COUNT; index++){}
}

/****************************************************************************
 Function
    latch_lo

 Description
   Sets the latch line for the shift register low, then delays
****************************************************************************/
static void latch_lo(void)
{
  volatile int index;
  *clrLATRegisters[Latch_Pin] = mapPinMap2BitPosn[Latch_Pin];
  for(index = 0; index < LATCH_DELAY_COUNT; index++){}
}
