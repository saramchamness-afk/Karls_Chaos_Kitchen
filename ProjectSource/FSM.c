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
#include "terminal.h"
#include "dbprintf.h"
#include "PIC32_SPI_HAL.h"
#include <stdlib.h>

/*----------------------------- Module Defines ----------------------------*/
// Timer Defines, one tick = 1 ms
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define THREE_SEC (ONE_SEC * 3)
#define FIVE_SEC (ONE_SEC * 5)

// Topping Station Defines
#define BUTTON_ENUM_2_LED_ENUM 3
#define NUM_TOPPINGS 3
#define TOPPING_SUCCESS 3 //length of sequence
#define TOPPING_FLASH_TIME 500 //how long to flash the target topping LED

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine.They should be functions
   relevant to the behavior of this state machine */
void ToggleStationLED(ShiftReg_LED_t WhichLED);
static uint8_t ToppingSequence(void);

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file
static State_t CurrentState;

// with the introduction of Gen2, we need a module level Priority var as well
static uint8_t MyPriority;

// general FSM variables
static bool StationLEDState;

// topping station variables
bool NewSequence;
static uint8_t toppingCount;
static bool roundActive;
static uint8_t sequenceIndex; //index in toppingArray
static bool ToppingLEDon;
int toppingArray[TOPPING_SUCCESS]; //array of toppings to be pressed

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

        // init topping sequence
        //ToppingSequence();
        NewSequence = true;
        sequenceIndex = 0;
        toppingCount = 0;
        ToppingLEDon = false;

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
        case ES_BTN_RELEASED:
          if(ThisEvent.EventParam == WELCOME){
            LED_OFF(WELCOME_BTN);
            LED_ON(TOPPING_STATION);
            StationLEDState = true;
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
            // print station message to LED Display
            ES_Timer_InitTimer(TOPPING_SERVICE_TIMER, THREE_SEC); // wait 3 sec before showing sequence
            if(NewSequence){
              // seed with the time the player pressed start so each game differs
              srand(ES_Timer_GetTime());
              ToppingSequence();
              NewSequence = false;
            }
            CurrentState = ShowingSequence;
          }
        break;
      }
    break;

    case ShowingSequence:
      DB_printf("\rMoved to ShowingSequence\r\n");
      switch(ThisEvent.EventType)
      {
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(TOPPING_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
          if (ThisEvent.EventParam == TOPPING_SERVICE_TIMER){
            if (ToppingLEDon == false) {
              LED_ON(toppingArray[sequenceIndex]);
              ToppingLEDon = true;
              ES_Timer_InitTimer(TOPPING_SERVICE_TIMER, TOPPING_FLASH_TIME);
            }
            
            else {
              LED_OFF(toppingArray[sequenceIndex]);
              ToppingLEDon = false;
              sequenceIndex++;

              if (sequenceIndex >= TOPPING_SUCCESS) {
                // toppingCount = 0; //reset count for next round (move to init & end of reading sequence?)
                CurrentState = ReadingSequence;
                DB_printf("\rFinished showing sequence\r\n");
                break;
              }

              else {
                ES_Timer_InitTimer(TOPPING_SERVICE_TIMER, TOPPING_FLASH_TIME);
              }
            }
          }
        break;
        case ES_BTN_RELEASED:
          // turn off the LED of whichever button was released, regardless of
          // what ActiveButton currently holds (it may have been overwritten
          // by a later press while this one was still held)
          if (ThisEvent.EventParam != WELCOME){
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
          DB_printf("\rButton LED turned off from ShowingSequence\r\n");
        break;
      }
    break;

    /* case NextTopping:
      switch(ThisEvent.EventType)
      {
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(TOPPING_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
        break;
        case ES_BTN_PRESSED:
          if(ThisEvent.EventParam == YEL){CurrentState = Wait4Button;}
        break;
      }
    break; */

    case ReadingSequence:
      // toppingCount = 0; //reset count every round
      switch(ThisEvent.EventType)
      {
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(TOPPING_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
        break;
        case ES_BTN_PRESSED:
          if(ThisEvent.EventParam != WELCOME){
            LED_ON(ThisEvent.EventParam+BUTTON_ENUM_2_LED_ENUM);
          }
          if (ThisEvent.EventParam == (toppingArray[toppingCount]-3)) //shift from LED pin to button pins (1-3)
          {
            toppingCount++;
            DB_printf("\rCorrect button pressed, Count = %d\r\n", toppingCount);
            if (toppingCount >= TOPPING_SUCCESS) {
              DB_printf("\rSequence completed successfully!\r\n");
              CurrentState = PotIdle;
              //reset for next round
              toppingCount = 0;
              NewSequence = true; // generate new sequence next time you enter showing sequence
              // change station LED
              LED_OFF(TOPPING_STATION);
              LED_ON(COOKING_STATION);
              StationLEDState = true;
              ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
            }
          } else {
            DB_printf("\rIncorrect button pressed, resetting sequence.\r\n");
            CurrentState = ShowingSequence; //reset for next round
            toppingCount = 0;
            // restart the replay from the first topping
            sequenceIndex = 0;
            ToppingLEDon = false;
            // the replay is driven by this timer, so it must be restarted
            ES_Timer_InitTimer(TOPPING_SERVICE_TIMER, ONE_SEC);
          }
        break;
        case ES_BTN_RELEASED:
          // turn off the LED of whichever button was released, regardless of
          // what ActiveButton currently holds (it may have been overwritten
          // by a later press while this one was still held)
          if (ThisEvent.EventParam != WELCOME){
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
          DB_printf("\rButton LED turned off from ReadingSequence\r\n");
        break;
      }
      // CurrentState = ButtonPress;
    break;

    case PotIdle:
      switch(ThisEvent.EventType)
      {
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(COOKING_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
        break;
        case ES_BTN_RELEASED:
          // turn off the LED of whichever button was released, regardless of
          // what ActiveButton currently holds (it may have been overwritten
          // by a later press while this one was still held)
          if (ThisEvent.EventParam != WELCOME){
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
          DB_printf("\rButton LED turned off from PotIdle\r\n");
        break;
      }
      // CurrentState = PotTracking;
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

static uint8_t ToppingSequence(void) {
  int min = 4, max = 6; //pins for LEDs on BTNs
  for (int i = 0; i < TOPPING_SUCCESS; i++) {
    toppingArray[i] = (rand() % (max - min + 1)) + min; //rand num between 4 and 6
    printf("%d ", toppingArray[i]);
  }
}
