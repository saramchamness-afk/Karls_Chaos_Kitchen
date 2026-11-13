/****************************************************************************
 Module
   FSM.c

 Revision
   1.0.1

 Description
   This is a template file for implementing flat state machines under the
   Gen2 Events and Services Framework.

 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 01/15/12 11:12 jec      revisions for Gen2 framework
 11/07/11 11:26 jec      made the queue static
 10/30/11 17:59 jec      fixed references to CurrentEvent in RunTemplateSM()
 10/23/11 18:20 jec      began conversion from SMTemplate.c (02/20/07 rev)
****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
/* include header files for this state machine as well as any machines at the
   next lower level in the hierarchy that are sub-machines to this machine
*/
#include "ES_Configure.h"
#include "ES_Framework.h"
#include "FSM.h"
#include "BTN_HAL.h"
#include "Debounce_Service.h"
#include "DM_Display.h"
#include "LED_HAL.h"
#include "PIC32_SPI_HAL.h"

/*----------------------------- Module Defines ----------------------------*/
// Timer Defines, one tick = 1 ms
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define FIVE_SEC (ONE_SEC * 5)

// Topping Station Defines
#define BUTTON_ENUM_2_LED_ENUM 3

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine.They should be functions
   relevant to the behavior of this state machine */
void ToggleStationLED(ShiftReg_LED_t WhichLED);

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file
static State_t CurrentState;

// with the introduction of Gen2, we need a module level Priority var as well
static uint8_t MyPriority;

static bool StationLEDState;
// static uint16_t ActiveButton; //remembers which button has been pressed during topping station

/*------------------------------ Module Code ------------------------------*/
/****************************************************************************
 Function
     InitFSM

 Parameters
     uint8_t : the priorty of this service

 Returns
     bool, false if error in initialization, true otherwise

 Description
     Saves away the priority, sets up the initial transition and does any
     other required initialization for this state machine
 Notes

 Author
     J. Edward Carryer, 10/23/11, 18:55
****************************************************************************/
bool InitFSM(uint8_t Priority)
{
  ES_Event_t ThisEvent;

  MyPriority = Priority;
  // put us into the Initial PseudoState
  CurrentState = InitPState;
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
     PostFSM

 Parameters
     EF_Event_t ThisEvent , the event to post to the queue

 Returns
     boolean False if the Enqueue operation failed, True otherwise

 Description
     Posts an event to this state machine's queue
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:25
****************************************************************************/
bool PostFSM(ES_Event_t ThisEvent)
{
  return ES_PostToService(MyPriority, ThisEvent);
}

/****************************************************************************
 Function
    RunFSM

 Parameters
   ES_Event_t : the event to process

 Returns
   ES_Event_t, ES_NO_EVENT if no error ES_ERROR otherwise

 Description
   add your description here
 Notes
   uses nested switch/case to implement the machine.
 Author
   J. Edward Carryer, 01/15/12, 15:23
****************************************************************************/
ES_Event_t RunFSM(ES_Event_t ThisEvent)
{
  ES_Event_t ReturnEvent;
  ReturnEvent.EventType = ES_NO_EVENT; // assume no errors

  switch (CurrentState)
  {
    case InitPState:        // If current state is initial Psedudo State
      if (ThisEvent.EventType == ES_INIT)    // only respond to ES_Init
      {
        // this is where you would put any actions associated with the
        // transition from the initial pseudo-state into the actual
        // initial state

        LED_ON(WELCOME_BTN);
        StationLEDState = true;
        ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
        // print welcome message or instructions

        // now put the machine into the actual initial state
        CurrentState = Wait2Start;
      }
    break;

    case Wait2Start:
      switch(ThisEvent.EventType)
      {
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(WELCOME_BTN);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
        break;
        case ES_BTN_PRESSED:
          if(ThisEvent.EventParam == WELCOME){
            LED_OFF(WELCOME_BTN);
            LED_ON(TOPPING_STATION);
            StationLEDState = true;
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
            // print station message to LED Display
            CurrentState = Wait4Button; //skips 2 states, need to change later
            //CurrentState = Wait4NextTopping;
          }
        break;
      }
    break;

    case Wait4NextTopping:
      CurrentState = NextTopping;
    break;

    case NextTopping:
      CurrentState = Wait4Button;
    break;

    case Wait4Button:
      switch(ThisEvent.EventType)
      {
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(TOPPING_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
          //maddie's topping code (other timer expirations?)
          // CurrentState = NextTopping;
        break;
        case ES_BTN_PRESSED:
          if(ThisEvent.EventParam != WELCOME){
            // ActiveButton = ThisEvent.EventParam; // remember which button is held
            LED_ON(ThisEvent.EventParam+BUTTON_ENUM_2_LED_ENUM);
          }
        break;
        case ES_BTN_RELEASED:
          // turn off the LED of whichever button was released, regardless of
          // what ActiveButton currently holds (it may have been overwritten
          // by a later press while this one was still held)
          if (ThisEvent.EventParam != WELCOME){
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
        break;
      }
      // CurrentState = ButtonPress;
    break;

    case ButtonPress:
      CurrentState = PotIdle;
    break;

    case PotIdle:
      CurrentState = PotTracking;
    break;

    case PotTracking:
      CurrentState = CheckDecibel;
    break;

    case CheckDecibel:
      CurrentState = ServoOn;
    break;

    case ServoOn:
      CurrentState = GameComplete;
    break;

    case GameComplete:
      CurrentState = Wait2Start;
    break;

    // repeat state pattern as required for other states
    default:
    {}
    break;
  }
  return ReturnEvent;
}

/****************************************************************************
 Function
     QuerySM

 Parameters
     None

 Returns
     State_t The current state of the state machine

 Description
     returns the current state of the state machine
 Notes

 Author
     J. Edward Carryer, 10/23/11, 19:21
****************************************************************************/
State_t QuerySM(void)
{
  return CurrentState;
}

/***************************************************************************
 private functions
 ***************************************************************************/

 void ToggleStationLED(ShiftReg_LED_t WhichLED){
  if(StationLEDState){
    LED_OFF(WhichLED);
    StationLEDState = false;
  }
  else if(!StationLEDState){
    LED_ON(WhichLED);
    StationLEDState = true;
  }
 }
