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
#include "LED_Service.h"

/*----------------------------- Module Defines ----------------------------*/
// these times assume a 10.000mS/tick timing
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define FIVE_SEC (ONE_SEC * 5)

#define ENTER_POST     ((MyPriority<<3)|0)
#define ENTER_RUN      ((MyPriority<<3)|1)
#define ENTER_TIMEOUT  ((MyPriority<<3)|2)

#define COL_PER_CHAR 4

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
// static MSGState_t MSGState;
int MSG_index;
bool MSG_done;
char MSG_buf[] = "For it is by grace you have been saved, through faith, and this is not from yourselves, it is the gift of God.";

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitMGS_Service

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
  MSG_index = 0;
  MSG_done = false;

  // When doing testing, it is useful to announce just which program is running.
  puts("\rInitializing the MSG Service \r");
  DB_printf( "\n\r\n");

  /********************************************
   in here you write your initialization code
   *******************************************/
  // initialize LED drive for testing/debug output
#ifdef BLINK_LED
  InitLED();
#endif
#ifdef TEST_INT_POST
  InitTMR2();
#endif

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
  /* ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

#ifdef _INCLUDE_BYTE_DEBUG_
  _HW_ByteDebug_SetValueWithStrobe( ENTER_RUN );
#endif  
  switch (ThisEvent.EventType)
  {
    case ES_INIT:
    {
      ES_Timer_InitTimer(MSG_SERVICE_TIMER, FIVE_SEC);
      puts("MSG Service:");
      DB_printf("\rES_INIT received in Service %d\r\n", MyPriority);
    }
    break;
    case ES_TIMEOUT:   // re-start timer & announce
    {
      if(ThisEvent.EventParam == MSG_SERVICE_TIMER)
      {
        if(MSG_index < (sizeof(MSG_buf)-1)){
          ES_Timer_InitTimer(MSG_SERVICE_TIMER, ONE_SEC);
          ThisEvent.EventType = ES_NEW_KEY;
          ThisEvent.EventParam = MSG_buf[MSG_index];
          PostLED_Service(ThisEvent);
          //DB_printf("ES_TIMEOUT received from Timer %d in Service %d\r\n", ThisEvent.EventParam, MyPriority);
          DB_printf("printing next character from MSG_buf: %c \r\n", MSG_buf[MSG_index]);
          MSG_index++;
        }
        else
        {
          MSG_index = 0;
        }
      }
    }
    break;
    default:
    {}
     break;
  }

  return ReturnEvent; */
}

/***************************************************************************
 private functions
 ***************************************************************************/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

