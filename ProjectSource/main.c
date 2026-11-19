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
  SPISetup_AssignDeviceCSPin(SPI_DEVICE_DISPLAY_1, SPI_RPA0);  // display 1 CS on RA0
  SPISetup_AssignDeviceCSPin(SPI_DEVICE_DISPLAY_2, SPI_RPA4);  // display 1 CS on RA0
  SPISetup_MapSDOutput(SPI_SPI1, SPI_RPA1); // assing A1 to SDO for SPI
  // Configure latch pin for the LED shift register
  LatchPin_Config(SPI_RPB10);

  // enable SPI
  SPISetup_EnableSPI(SPI_SPI1);

  // initialize display
  bool DM_init_1 = false;
  while(!DM_init_1){
      DM_init_1 = DM_TakeInitDisplayStep(Display_1);
  }

  bool DM_init_2 = false;
  while(!DM_init_2){
      DM_init_2 = DM_TakeInitDisplayStep(Display_2);
  }

  // initialize button input pins
  ConfigureButtonInputPin(WELCOME);
  ConfigureButtonInputPin(RED);
  ConfigureButtonInputPin(YEL);
  ConfigureButtonInputPin(GRN);

  //vibe motor
  ANSELBbits.ANSB2 = 0;  // Cofigure RB2 pin as a digital output
  TRISBbits.TRISB2 = 0;  // Set pin direction as output.

  //Cooking station
  //Configure pin 26 for lin pot
  TRISBbits.TRISB15 = 1;
  ANSELBbits.ANSB15 = 1;

  //TREAT station
  // Configure pin 7 (RB3) = AN5 for mic
  ANSELBbits.ANSB3 = 1;  // Configure pin as analog input
  TRISBbits.TRISB3 = 1;  // Set pin direction as input

  //read lowest channel first: [0] = AN5 (mic), [1] = AN9 (pot)
  while(!ADC_ConfigAutoScan(BIT5HI | BIT9HI));
  while(IFS0bits.AD1IF == false) {

  } //wait for setup before reading adc

  //Configure pin 11 (RB4) for servo motor
    TRISBbits.TRISB4 = 0;      // RB4 as output

    //Peripheral Pin Select (PPS)
    RPB4Rbits.RPB4R = 0b0101;  // OC1: RPB4

    //Configure timer 2
    T2CON = 0x0000;             // disable timer 2, clear settings
    TMR2 = 0;                   // Reset timer count
    T2CONbits.TCKPS = 0b011;    // Prescaler = 1:8
    PR2 = 49999;                // 20s period, 50 Hz clock

    //Configure output compare module (OC1)
    OC1CON = 0x0000;            // Disable OC1, clear settings
    OC1CONbits.OCTSEL = 0;      // select timer 2
    OC1CONbits.OCM = 0b110;     // Mode 6: PWM mode, fault pin disabled

    OC1RS = 3350;               // stop: 3750 (good time is 3800), 4500
    OC1R = 3350;                // 
    T2CONbits.TON = 1;          // Start Timer 2
    //OC1CONbits.ON = 1;          // OC1 on

    //Configure pin 23 (RB12) for opto reflector sensor
    TRISBbits.TRISB12 = 1;      // RB12 as input
    ANSELBbits.ANSB12 = 0;      // turn analog off for RB12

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

