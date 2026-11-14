/****************************************************************************
 Module
     main.c
 Description
     starter main() function for Events and Services Framework applications
 Notes

*****************************************************************************/
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
#include "stdlib.h"

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_Port.h"
#include "PIC32_SPI_HAL.h"
#include "BTN_HAL.h"
#include "DM_Display.h"
#include "LED_HAL.h"
#include "EventCheckers.h"
#include "PIC32_AD_Lib.h"


void main(void)
{
  ES_Return_t ErrorType = Success;

  _HW_PIC32Init(); // basic PIC hardware init
  // Your hardware initialization function calls go here
  
  // set up SPI
  SPISetup_BasicConfig(SPI_SPI1);
  SPISetup_SetLeader(SPI_SPI1, SPI_SMP_MID);
  SPISetEnhancedBuffer(SPI_SPI1, true);
  SPISetup_SetClockIdleState(SPI_SPI1, SPI_CLK_HI);
  SPISetup_SetActiveEdge(SPI_SPI1, SPI_SECOND_EDGE);
  SPISetup_SetXferWidth(SPI_SPI1, SPI_16BIT);
  SPISetup_SetBitTime(SPI_SPI1, 10000); // 100 kHz bit clock (10,000 ns period)
  SPISetup_MapSSOutput(SPI_SPI1, SPI_NO_PIN);          // hardware SS off: software CS
  SPISetup_AssignDeviceCSPin(SPI_DEVICE_DISPLAY, SPI_RPA0);  // display CS on RA0
  SPISetup_MapSDOutput(SPI_SPI1, SPI_RPA1); // assing A1 to SDO for SPI
  // Configure latch pin for the LED shift register
  LatchPin_Config(SPI_RPB10);

  // enable SPI
  SPISetup_EnableSPI(SPI_SPI1);

  // initialize display
  bool DM_init = false;
  while(!DM_init){
      DM_init = DM_TakeInitDisplayStep();
  }

  // initialize button input pins
  ConfigureButtonInputPin(WELCOME);
  ConfigureButtonInputPin(RED);
  ConfigureButtonInputPin(YEL);
  ConfigureButtonInputPin(GRN);

  //cooking station
  //Configure pin 26
  TRISBbits.TRISB15 = 1;
  ANSELBbits.ANSB15 = 1;
  ADC_ConfigAutoScan(BIT9HI);   // AN9 = RB15 = pin 26
  while(IFS0bits.AD1IF == false) {

  } //wait for setup before reading adc

  InitEventCheckers(); // must run after pins are configured

  // now initialize the Events and Services Framework and start it running
  ErrorType = ES_Initialize(ES_Timer_RATE_1mS);
  if (ErrorType == Success)
  {
    ErrorType = ES_Run();
  }
  //if we got to here, there was an error
  switch (ErrorType)
  {
    case FailedPost:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPost == ErrorType );
      //DB_printf("Failed on attempt to Post\n");
    }
    break;
    case FailedPointer:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedPointer  == ErrorType );
//      DB_printf("Failed on NULL pointer\n");
    }
    break;
    case FailedInit:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedInit  == ErrorType );
//      DB_printf("Failed Initialization\n");
    }
    break;
    default:
    {
      ErrorType = 0; // a hack to get a readable assert message
      assert( FailedOther  == ErrorType );
//      DB_printf("Other Failure\n");
    }
    break;
  }
  for ( ; ;)
  {
    ;
  }
}

