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

#include <xc.h>

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "ES_DeferRecall.h"
#include "FSM.h"
#include "BTN_HAL.h"
//#include "ES_Port.h"
//#include "terminal.h"

#include "Debounce_Service.h"
#include "DM_Display.h"
#include "LED_HAL.h"
#include "terminal.h"
#include "dbprintf.h"
#include "PIC32_SPI_HAL.h"
#include <stdlib.h>
#include "PIC32_AD_Lib.h"
#include "dbprintf.h"
#include "stdlib.h"

/*----------------------------- Module Defines ----------------------------*/
// Timer Defines, one tick = 1 ms
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define THREE_SEC (ONE_SEC * 3)
#define FIVE_SEC (ONE_SEC * 5)

// Topping Station Defines
#define BUTTON_ENUM_2_LED_ENUM 3

//Cooking station defines
#define NUM_ZONES 5
#define COOKING_SUCCESS 5
#define COOKING_TIME 5000 //
#define DWELL_TIME 2000 //hold in target zone for 2s (1ms ticks)
#define MOVE_HYST 8 //what counts as a movement
#define FILTER_SHIFT 2
#define ZONE_HYST 10
#define ZONE_WIDTH  ((1023 + 1) / NUM_ZONES)
#define NUM_TOPPINGS 3
#define TOPPING_SUCCESS 3 //length of sequence
#define TOPPING_FLASH_TIME 500 //how long to flash the target topping LED

/*---------------------------- Module Functions ---------------------------*/
/* prototypes for private functions for this machine.They should be functions
   relevant to the behavior of this state machine */
void ToggleStationLED(ShiftReg_LED_t WhichLED);

// Cooking station prototypes
static void PotChecker_Init(void);
bool Check4PotMoved(void);
static uint8_t Zone(uint16_t pot_value);
static uint8_t UpdateZone(uint16_t pot_value);
static uint8_t NewZone(void);
static void StartRound(void);
static void EndRound(bool hit);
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

//Cooking station vars
static int32_t currentPotPosition;
static int32_t lastPotPosition;
static uint8_t lastZone;
static uint8_t currentZone;
static uint8_t targetZone;
static uint8_t cookCount;
static bool roundActive;
static uint8_t targetZone, cookCount, roundCount;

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
    
      cookCount = 0;
      targetZone = NUM_ZONES;
      currentZone = Zone((uint16_t)currentPotPosition);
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
      //ES_Timer_InitTimer(CookingService_timer, 2000); //2000ms = 2s timer
      StartRound(); 
    
    break;

    case PotTracking:
      switch (ThisEvent.EventType) {
        
        case ES_POT_MOVED:

          lastZone = currentZone;
          currentZone = UpdateZone(ThisEvent.EventParam);
          if (roundActive && (currentZone == targetZone) && (lastZone != targetZone)) {
            ES_Timer_InitTimer(Cooking_Dwell_Timer, DWELL_TIME); //just entered target zone: start dwell
          }
          else if ((currentZone != targetZone) && (lastZone == targetZone)) {
            ES_Timer_StopTimer(Cooking_Dwell_Timer); //left target zone: cancel dwell
          }
          break;

        case ES_TIMEOUT:
          if (ThisEvent.EventParam == Cooking_Dwell_Timer)
          {
            if (roundActive && (currentZone == targetZone)) {
              DB_printf("Cooking done in zone %d\r\n", currentZone);
              EndRound(true); //held in target zone for DWELL_TIME, so count as a hit
            }
          }
          else if (ThisEvent.EventParam == CookingService_timer)
          {
            DB_printf("ES_TIMEOUT received from Timer %d in PotTracking %d\r\n", ThisEvent.EventParam, MyPriority);
            if (roundActive) {
              EndRound(false); //ignore
            }
          }
          
          break;
      }
      break;  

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

 //Cooking station
static void PotChecker_Init(void)
{
  uint32_t adc[1];
  ADC_MultiRead(adc);                     //read
  currentPotPosition = (int32_t)adc[0];
  lastPotPosition = currentPotPosition;
}

bool Check4PotMoved(void)
{
  uint32_t adc[1];
  ADC_MultiRead(adc);

  // store the new reading (filtered) before comparing
  //currentPotPosition += ((int32_t)adc[0] - currentPotPosition) >> FILTER_SHIFT;
  currentPotPosition += ((int32_t)adc[0] - currentPotPosition);

  if (abs(currentPotPosition - lastPotPosition) > MOVE_HYST)
  {
    lastPotPosition = currentPotPosition;

    ES_Event_t ThisEvent;
    ThisEvent.EventType  = ES_POT_MOVED;
    ThisEvent.EventParam = (uint16_t)currentPotPosition;
    PostFSM(ThisEvent);
    //DB_printf("\rES_POT_MOVED value %d\r\n", ThisEvent.EventParam); //test print current pot value
    return true;
  }
  return false;
}


static uint8_t Zone(uint16_t v)
{
  uint8_t z = (uint8_t)(v / ZONE_WIDTH);
  if (z >= NUM_ZONES) {
    return NUM_ZONES - 1;   //BC, if zone = 5 (invalid), return zone = 4
  }
  else {
    return z;
  }
}

static uint8_t UpdateZone(uint16_t v)
{
  int lo = currentZone * ZONE_WIDTH;
  int hi = lo + ZONE_WIDTH;
  
  if ((int)v < lo - ZONE_HYST || (int)v >= hi + ZONE_HYST)
  {
    return Zone(v);
  }
  return currentZone;
}

static uint8_t NewZone(void) {
  uint8_t z;
  do { z = (uint8_t)(rand() % NUM_ZONES); } while (z == targetZone || z == currentZone); //exclude current zone
  return z;
}

static void StartRound(void)
{
  ES_Event_t ReturnEvent;
  ES_Event_t NewEvent;
  targetZone  = NewZone();
  roundActive = true;
  LED_ON(targetZone+7); //offset for shift register assignment
  ES_Timer_InitTimer(CookingService_timer, COOKING_TIME);
  DB_printf("\r Target Zone = %d\r\n", targetZone); //test
 
  // Pot already resting in the new target zone: no movement will follow, so
  // post the current reading to ourselves and let the normal path score it.
  /*
  if (currentZone == targetZone)
  {
    ES_Event_t NewEvent = {ES_POT_MOVED, (uint16_t)currentPotPosition };
    PostCookingService(NewEvent);
  }
  */
}

static void EndRound(bool hit)
{
  roundActive = false;
  ES_Timer_StopTimer(CookingService_timer);
  ES_Timer_StopTimer(Cooking_Dwell_Timer);
  LED_OFF(targetZone+7); //offset for shift register assignment
  //roundCount++;
 
  if (hit) {
    cookCount++;
    DB_printf("\rhit.  count = %d\r\n", cookCount); //test
  }
  
  else  {
    DB_printf("\r miss.  count = %d\r\n", cookCount); //test
  }
 
  if (cookCount >= COOKING_SUCCESS)
  {
    DB_printf("\r Success  count = %d\r\n", cookCount); //test
    //ES_Timer_StopTimer(IDLE_TIMER);
    //ES_Event_t done = { ES_COOKING_COMPLETE, cookCount };
    //PostMasterService(done);

    //motor test
    
    ES_Event_t NewEvent = {ES_COOKING_COMPLETE, 1};
    PostFSM(NewEvent);

    CurrentState = CheckDecibel;
  }
  else
  {
    StartRound();
  }
}
