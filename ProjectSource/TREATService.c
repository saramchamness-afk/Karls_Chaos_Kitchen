/****************************************************************************
 Module
   TREATService.c

 Revision
   1.0.1

 Description
   This is the TREAT service to add characters to the display.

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
//#include "../ProjectHeaders/TestHarnessService0.h"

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
//added
#include "TREATService.h"
#include "PIC32_SPI_HAL.h"
#include "DM_Display.h"
#include "PIC32_AD_Lib.h"
#include "stdlib.h"
#include "FSM.h"

/*----------------------------- Module Defines ----------------------------*/
// these times assume a 10.000mS/tick timing
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define FIVE_SEC (ONE_SEC * 5)

#define ENTER_POST     ((MyPriority<<3)|0)
#define ENTER_RUN      ((MyPriority<<3)|1)
#define ENTER_TIMEOUT  ((MyPriority<<3)|2)

#define DISPENSING_TIME 500
#define MOTOR_WAIT 200

typedef enum {InitPStateMotor, ReceivingSignal} TREATState_t;
/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this service.They should be functions
   relevant to the behavior of this service
*/

/*---------------------------- Module Variables ---------------------------*/
// with the introduction of Gen2, we need a module level Priority variable
static uint8_t MyPriority;
// add a deferral queue for up to 3 pending deferrals +1 to allow for overhead
static ES_Event_t DeferralQueue[3 + 1];
static TREATState_t  CurrentState;

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitTestHarnessService0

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
bool InitTREATService(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;

  /********************************************
   in here you write your initialization code
   *******************************************/

  // initialize deferral queue for testing Deferal function
  ES_InitDeferralQueueWith(DeferralQueue, ARRAY_SIZE(DeferralQueue));
  // initialize LED drive for testing/debug output

  CurrentState = InitPStateMotor;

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
     PostTestHarnessService0

 Parameters
     ES_Event ThisEvent ,the event to post to the queue

 Returns
     bool false if the Enqueue operation failed, true otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostTREATService(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunTestHarnessService0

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
ES_Event_t RunTREATService(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ES_Event_t NewEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors
  static char DeferredChar = '1';

  switch (CurrentState)
  {
    case InitPStateMotor:
    
      if (ThisEvent.EventType == ES_INIT) {
        DB_printf("\rES_INIT received in TREATService %d\r\n", MyPriority);
        CurrentState = ReceivingSignal;
      }
      break;

    case ReceivingSignal:

    //IR + motor test
    switch (ThisEvent.EventType)
    {
      case ES_MOTOR_ON:
        OC1CONbits.ON = 1;          // OC1 on  
        DB_printf("ES_MOTOR_ON in TREATService\r\n");
        break;
      
      case ES_MOTOR_WAITING:
        ES_Timer_InitTimer(TREATService_timer, MOTOR_WAIT);
        break;

      case ES_TIMEOUT: // turns motor off
        if (ThisEvent.EventParam == TREATService_timer){
          OC1CONbits.ON = 0;          // OC1 off
          DB_printf("ES_MOTOR_OFF in TREATService\r\n");
        }
        break;

      /* case ES_MOTOR_OFF:
        OC1CONbits.ON = 0;          // OC1 off
        DB_printf("ES_MOTOR_OFF in TREATService\r\n");
        break; */
    }
    break;

    default:
    {}
     break;
  }

  return ReturnEvent;
}
/*------------------------------- Private function -------------------------------*/

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/

