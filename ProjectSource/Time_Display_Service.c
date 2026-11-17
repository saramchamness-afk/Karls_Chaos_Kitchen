/****************************************************************************
 Module
   Time_Display_Service.c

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
#include "../ProjectHeaders/Time_Display_Service.h"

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
#define SCROLL_TIME 200

#define ENTER_POST     ((MyPriority<<3)|0)
#define ENTER_RUN      ((MyPriority<<3)|1)
#define ENTER_TIMEOUT  ((MyPriority<<3)|2)

#define COL_PER_CHAR 4
#define COL_2_SCROLL 4
#define NUM_ROWS   8

#define NUM_MESSAGES 6

typedef enum {
  Init,
  Idle,
  UpdatingDisplay
} TimeDisplayState_t; // define states for this service

//#define TEST_INT_POST
//#define BLINK LED
/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/
/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;
// state variable
static TimeDisplayState_t TimeDisplayState;

// display messages
static const char TimeChars[] = {"TIME: "};

// next character for display
static bool PendingNewTime;
static ES_Event_t PendingEvent;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     Init_Time_Display_Service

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
bool Init_Time_Display_Service(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;

  TimeDisplayState = Init;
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
     Post_Time_Display_Service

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
bool Post_Time_Display_Service(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    Run_Time_Display_Service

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
ES_Event_t Run_Time_Display_Service(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  switch (TimeDisplayState)
  {
    case Init:
      if(ThisEvent.EventType == ES_INIT){
        TimeDisplayState = Idle;
        PendingNewTime = false;
      }
    break;

    case Idle:
    {
      if(ThisEvent.EventType == ES_NEW_TIME){ // add first message char to display
        DM_ClearDisplayBuffer(Display_2);
        uint8_t charIndex;
        uint8_t time = ThisEvent.EventParam;
        char tens = '0' + (time/10) % 10;
        char ones = '0' + (time %10);
        for(charIndex=0; charIndex < sizeof(TimeChars)-1; charIndex++){
          DM_ScrollDisplayBuffer(Display_2, COL_2_SCROLL);
          DM_AddChar2DisplayBuffer(Display_2, TimeChars[charIndex]);
        }
        DM_ScrollDisplayBuffer(Display_2, COL_2_SCROLL);
        DM_AddChar2DisplayBuffer(Display_2, tens); // set to 0 for now
        DM_ScrollDisplayBuffer(Display_2, COL_2_SCROLL);
        DM_AddChar2DisplayBuffer(Display_2, ones); // set to 0 for now
        DM_TakeDisplayUpdateStep(Display_2); // take first display update step
        TimeDisplayState = UpdatingDisplay;
        ThisEvent.EventType = ES_UPDATE_DISP_2;
        Post_Time_Display_Service(ThisEvent);
      }
    }
    break;
    case UpdatingDisplay:
    {
      if(ThisEvent.EventType == ES_UPDATE_DISP_2)
      {
        if(DM_TakeDisplayUpdateStep(Display_2) == true){
          TimeDisplayState = Idle;
          if(PendingNewTime){
            Post_Time_Display_Service(PendingEvent);
            PendingNewTime = false;
          }
        }
        else{
          ThisEvent.EventType = ES_UPDATE_DISP_2;
          Post_Time_Display_Service(ThisEvent);
        }
      }
      if(ThisEvent.EventType == ES_NEW_TIME)
      {
        PendingNewTime = true;
        PendingEvent.EventType = ES_NEW_TIME;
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

