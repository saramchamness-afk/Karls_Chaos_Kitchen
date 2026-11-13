/****************************************************************************
 Module
   Debounce_Service.c

 Revision
   1.0.1

 Description
   This service handles button detection and debounce.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
// This module
#include "../ProjectHeaders/Debounce_Service.h"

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
#include "Display_Service.h"
#include "BTN_HAL.h"
#include "FSM.h"

/*----------------------------- Module Defines ----------------------------*/
// these times assume a 10.000mS/tick timing
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define FIVE_SEC (ONE_SEC * 5)
#define DEBOUNCE 20

#define ENTER_POST     ((MyPriority<<3)|0)
#define ENTER_RUN      ((MyPriority<<3)|1)
#define ENTER_TIMEOUT  ((MyPriority<<3)|2)

#define NUM_BUTTONS 4
#define BTN_TIMER_BASE WELCOME_BTN_TIMER

typedef enum{
  Waiting,
  DebounceFall,
  DebounceRise
} DebounceState_t;

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/
/* #ifdef BLINK_LED
static void InitLED(void);
static void BlinkLED(void);
#endif

#ifdef TEST_INT_POST
static void InitTMR2(void);
static void StartTMR2(void);
#endif */
/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;
static DebounceState_t DebounceState[NUM_BUTTONS]; // state variable array
// int MSG_index;
// bool MSG_done;
// char MSG_buf[] = "For it is by grace you have been saved, through faith, and this is not from yourselves, it is the gift of God.";

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitDebounce_Service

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
bool InitDebounce_Service(uint8_t Priority)
{

  MyPriority = Priority;

  // When doing testing, it is useful to announce just which program is running.
  puts("\rInitializing the Debounce Service \r");
  DB_printf( "\n\r\n");

  /********************************************
   in here you write your initialization code
   *******************************************/
  // initialize LED drive for testing/debug output
/* #ifdef BLINK_LED
  InitLED();
#endif
#ifdef TEST_INT_POST
  InitTMR2();
#endif */

  // post the initial transition event
  /* ThisEvent.EventType = ES_INIT;
  if (ES_PostToService(MyPriority, ThisEvent) == true)
  {
    return true;
  }
  else
  {
    return false;
  } */

  for(uint8_t i=0; i < NUM_BUTTONS; i++){DebounceState[i] = Waiting;}
  return true;
}

/****************************************************************************
 Function
     PostDebounce_Service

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
bool PostDebounce_Service(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunDebounce_Service

 Parameters
   ES_Event : the event to process

 Returns
   ES_Event, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   detects a button press and performs debounce
 Notes

 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/
ES_Event_t RunDebounce_Service(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent = { ES_NO_EVENT, 0}; // assume no errors
  Button_t btn;

  if (ThisEvent.EventType == ES_TIMEOUT)
  {
    if (ThisEvent.EventParam < BTN_TIMER_BASE || ThisEvent.EventParam >= BTN_TIMER_BASE + NUM_BUTTONS) return ReturnEvent; // only respond to timeout events for buttons
    btn = ThisEvent.EventParam - BTN_TIMER_BASE; // translate the button timer number to the button number in the Button_t enum
  }
  else if (ThisEvent.EventType == ES_BTN_RISE || ThisEvent.EventType == ES_BTN_FALL) {
    btn = ThisEvent.EventParam;
    if (btn >= NUM_BUTTONS) return ReturnEvent;
  }
  else {
    return ReturnEvent;
  }

  switch (DebounceState[btn])
  {
    case Waiting:
    {
      switch (ThisEvent.EventType)
      {
        case ES_BTN_RISE:
        {
          ES_Timer_InitTimer(BTN_TIMER_BASE + btn, DEBOUNCE);
          DebounceState[btn] = DebounceRise;
        }
        break;
        case ES_BTN_FALL:
        {
          ES_Timer_InitTimer(BTN_TIMER_BASE + btn, DEBOUNCE);
          DebounceState[btn] = DebounceFall;
        }
        break;
      }
    }
    break;
    case DebounceFall:
    {
      switch (ThisEvent.EventType)
      {
        case ES_BTN_RISE:
        {
          DebounceState[btn] = Waiting;
        }
        break;
        case ES_TIMEOUT:
        {
          ES_Event_t Out = { ES_BTN_PRESSED, btn};
          // post only to consumers; ES_PostAll would send it back to this
          // service and restart the debounce on our own output
          PostFSM(Out);
          DebounceState[btn] = Waiting;
        }
        break;
      }
    }
    break;
    case DebounceRise:
    {
      switch (ThisEvent.EventType)
      {
        case ES_BTN_FALL:
        {
          DebounceState[btn] = Waiting;
        }
        break;
        case ES_TIMEOUT:
        {
          ES_Event_t Out = { ES_BTN_RELEASED, btn};
          PostFSM(Out);
          DebounceState[btn] = Waiting;
        }
        break;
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

