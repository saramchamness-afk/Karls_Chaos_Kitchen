/****************************************************************************
 Module
   MSG_Service.c

 Revision
   1.0.1

 Description
   This is the first service for the Test Harness under the
   Gen2 Events and Services Framework.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 10/26/17 18:26 jec     moves definition of ALL_BITS to ES_Port.h
 10/19/17 21:28 jec     meaningless change to test updating
 10/19/17 18:42 jec     removed referennces to driverlib and programmed the
                        ports directly
 08/21/17 21:44 jec     modified LED blink routine to only modify bit 3 so that
                        I can test the new new framework debugging lines on PF1-2
 08/16/17 14:13 jec      corrected ONE_SEC constant to match Tiva tick rate
 11/02/13 17:21 jec      added exercise of the event deferral/recall module
 08/05/13 20:33 jec      converted to test harness service
 01/16/12 09:58 jec      began conversion from TemplateFSM.c
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/MSG_Service.h"

// debugging printf()

// Hardware
#include <xc.h>
//#include <proc/p32mx170f256b.h>

// Event & Services Framework
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_DeferRecall.h"
#include "ES_Port.h"
#include "terminal.h"
#include "dbprintf.h"
#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"

/*----------------------------- Module Defines ----------------------------*/
// these times assume a 1 mS/tick timing
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define FIVE_SEC (ONE_SEC * 5)
#define SCROLL_TIME 60

#define ENTER_POST     ((MyPriority<<3)|0)
#define ENTER_RUN      ((MyPriority<<3)|1)
#define ENTER_TIMEOUT  ((MyPriority<<3)|2)

#define COL_PER_CHAR 4
#define COL_2_SCROLL 1

#define NUM_MESSAGES 7

typedef enum {
  Init,
  Idle,
  UpdatingDisplay
} LEDState_t; // define states for this service

//#define TEST_INT_POST
//#define BLINK LED
/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/
#ifdef BLINK_LED
static void InitLED(void);
static void BlinkLED(void);
#endif

#ifdef TEST_INT_POST
static void InitTMR2(void);
static void StartTMR2(void);
#endif
/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;
// state variable
static LEDState_t LEDState;

// display messages
static const char *messages[] = {
  "Welcome to Karl's Chaos Kitchen! Let's make a pizza! Press the flashing button to start",
  "Remember the sequence to place the toppings in the correct order",
  "Time to cook! Move the pizza into the right heat zone",
  "Yell \"yes chef!\"",
  "Louder!",
  "Pizza completed! Press the flashing button to play again",
  "Timeout, restarting game"
};

// next character for display
static char NextChar;
static int MessageNum;
static int MessageIndex;
static bool PendingMessage;
static bool PushMessage;
static int PushIndex;
static ES_Event_t PendingEvent;
static int8_t ColumnCounter;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitMSG_Service

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, and does any
     other required initialization for this service
 Notes

 Author
     J. Edward Carryer, 01/16/12, 10:00
****************************************************************************/
bool InitMSG_Service(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;

  LEDState = Init;
  // post the initial transition event
  ThisEvent.EventType = ES_INIT;
  if (ES_PostToService(MyPriority, ThisEvent) == true)
  {
    return true;
  }
  else
  {
    return false;
  }
}

/****************************************************************************
 Function
     PostMSG_Service

 Parameters
     ES_Event ThisEvent, the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostMSG_Service(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunMSG_Service

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes

 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/
ES_Event_t RunMSG_Service(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  switch (LEDState)
  {
    case Init:
      if(ThisEvent.EventType == ES_INIT){
        MessageIndex = 0;
        MessageNum = 0;
        LEDState = Idle;
        PendingMessage = false;
        PushMessage = false;
        PushIndex = 0;
      }
    break;

    case Idle:
    {
      if(ThisEvent.EventType == ES_PRINT_MSG){ // add first message char to display
        if(ThisEvent.EventParam < NUM_MESSAGES){
          MessageIndex = 0;
          PushMessage = false;
          PushIndex = 0;
          ColumnCounter = 0;
          DM_ClearDisplayBuffer(Display_1);
          MessageNum = ThisEvent.EventParam;
          ThisEvent.EventType = ES_NEW_CHAR;
        }
      }
      if((ThisEvent.EventType == ES_TIMEOUT) && (ThisEvent.EventParam == MSG_SERVICE_TIMER)){
        ThisEvent.EventType = ES_NEW_CHAR;
      }
      if(ThisEvent.EventType == ES_NEW_CHAR){ // add first message char to display
        
        if (ColumnCounter == 0){
          if(PushMessage){
            NextChar = ' ';
            PushIndex++;

          if(PushIndex >= 8){
            PushMessage=false;
            PushIndex = 0;
            MessageIndex = 0;
          }
          }

          else{
            NextChar = messages[MessageNum][MessageIndex];
            MessageIndex++;
          }
          if(NextChar == '\0'){
            MessageIndex = 0; // reset for next message
            PushMessage = true;
            ThisEvent.EventType = ES_NEW_CHAR;
            PostMSG_Service(ThisEvent);
            break;
          }

          DM_ScrollDisplayBuffer(Display_1,   COL_2_SCROLL);
          DM_AddChar2DisplayBuffer(Display_1, NextChar); //add next character
        }

        else {
          DM_ScrollDisplayBuffer(Display_1, COL_2_SCROLL); //shift by 1 column
        }

        ColumnCounter = (ColumnCounter + 1) % COL_PER_CHAR; //next char only on ColumnCounter == 0

        DM_TakeDisplayUpdateStep(Display_1);
        LEDState = UpdatingDisplay;
        ThisEvent.EventType = ES_UPDATE_DISP_1;
        PostMSG_Service(ThisEvent);
        
      }
    }
    break;

    case UpdatingDisplay:
    {
      if(ThisEvent.EventType == ES_UPDATE_DISP_1)
      {
        if(DM_TakeDisplayUpdateStep(Display_1) == true){
          ES_Timer_InitTimer(MSG_SERVICE_TIMER, SCROLL_TIME);
          LEDState = Idle;
          if(PendingMessage){
            PostMSG_Service(PendingEvent);
            PendingMessage = false;
          }
        }
        else{
          ThisEvent.EventType = ES_UPDATE_DISP_1;
          PostMSG_Service(ThisEvent);
        }
      }
      if(ThisEvent.EventType == ES_PRINT_MSG)
      {
        PendingMessage = true;
        PendingEvent.EventType = ES_PRINT_MSG;
        PendingEvent.EventParam = ThisEvent.EventParam;
      }
    }
    break;
    default:
    {}
     break;
  }

  return ReturnEvent;
}

/***************************************************************************
 private functions
 ***************************************************************************/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

