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
#include "MSG_Service.h"
#include "Time_Display_Service.h"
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
#include "TREATService.h"
#include "VibeService.h"

/*----------------------------- Module Defines ----------------------------*/
// Timer Defines, one tick = 1 ms
#define ONE_SEC 1000
#define HALF_SEC (ONE_SEC / 2)
#define TWO_SEC (ONE_SEC * 2)
#define THREE_SEC (ONE_SEC * 3)
#define FIVE_SEC (ONE_SEC * 5)
#define SEVEN_SEC (ONE_SEC * 7)

//global defines
#define CHECK_TIME 1000 //1s

// Topping Station Defines
#define BUTTON_ENUM_2_LED_ENUM 3

//Cooking station defines
#define NUM_ZONES 5
#define COOKING_SUCCESS 5
#define COOKING_TIME 2500 //how long to light a random led
#define DWELL_TIME 500 //hold in target zone for 2s (1ms ticks)
#define MOVE_HYST 8 //what counts as a movement
#define FILTER_SHIFT 2
#define ZONE_HYST 10
#define ZONE_WIDTH  ((1023 + 1) / NUM_ZONES)
#define NUM_TOPPINGS 3
#define TOPPING_SUCCESS 7 //length of sequence
#define TOPPING_FLASH_TIME 500 //how long to flash the target topping LED

//TREAT station defines
#define HUND_SEC (ONE_SEC / 10)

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
static void ToppingSequence(void);
static void ResetGame();

// TREAT station prototypes
bool Check4IRSensor(void);

/*---------------------------- Module Variables ---------------------------*/
// everybody needs a state variable, you may need others as well.
// type of state variable should match htat of enum in header file
static State_t CurrentState;

// with the introduction of Gen2, we need a module level Priority var as well
static uint8_t MyPriority;

// general FSM variables
static bool StationLEDState;
static uint32_t StartTime; //time at start of play
static uint32_t RunTime;
static uint32_t TimeoutCount;
static uint32_t GameTime; //total gameplay time
static bool Complete; // true when game is complete, enables timout and reset to welcome after completion
// static bool Wait4TimeoutMSG;

// topping station variables
bool NewSequence;
static uint8_t toppingCount;
//static bool roundActive;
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

//TREAT station vars
static uint32_t micVolt[2]; // ADC returns 2 channels: [0] = mic (AN5), [1] = pot (AN9)
static int32_t avgArray[50];
static int avgIndex = 0;
static int32_t avg = 0;
static int32_t sum = 0;
static int32_t max = 0;
static int32_t min = 1032;
static int32_t magnitude = 0;

static int32_t currentServoPosition;
static int32_t lastServoPosition;
static bool lastIRState = true; //true = no IR detected, false = IR detected
static bool ServoDone;

// Print Display Message
static ES_Event_t print;

// Timer Display Event
static ES_Event_t PrintTime;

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

  lastIRState = PORTBbits.RB12; //initialize last IR state (TREAT station)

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

  if((ThisEvent.EventType == ES_TIMEOUT) && (ThisEvent.EventParam == GLOBAL_TIMER))
  {
    if(!Complete){
      RunTime++;
      PrintTime.EventParam = RunTime;
      Post_Time_Display_Service(PrintTime);
    }

    TimeoutCount++;

    if((!Complete && RunTime >= 100) || (TimeoutCount == 20))
    {
      CurrentState = InitPState;
      ES_Event_t InitEvent = {ES_INIT, 0};
      PostFSM(InitEvent);
      RunTime = 0;
      TimeoutCount = 0;
      ES_Timer_StopTimer(GLOBAL_TIMER);
      ES_Event_t NewEvent = {ES_VIBE_ON, 1};
      PostVibeService(NewEvent);
    }
    else{
      ES_Timer_InitTimer(GLOBAL_TIMER, CHECK_TIME);
    }
  }

  //vibe motor
  if ((ThisEvent.EventType == ES_TIMEOUT) && (ThisEvent.EventParam == VIBE_TIMER)) {
    ES_Event_t NewEvent = {ES_VIBE_OFF, 1};
    PostVibeService(NewEvent);
  }

  switch (CurrentState)
  {
  
    case InitPState:        // If current state is initial Psedudo State
      if (ThisEvent.EventType == ES_INIT)    // only respond to ES_Init
      {
        // this is where you would put any actions associated with the
        // transition from the initial pseudo-state into the actual
        // initial state
        ResetGame();

        // flash welcome button
        LED_ON(WELCOME_BTN);
        StationLEDState = true;
        ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);

        // print welcome message
        print.EventType = ES_PRINT_MSG;
        print.EventParam = WelcomeMessage;
        PostMSG_Service(print);

        // print time 00 to display
        PrintTime.EventType = ES_NEW_TIME;
        PrintTime.EventParam = 0;
        Post_Time_Display_Service(PrintTime);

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
            TimeoutCount = 0;
            LED_OFF(WELCOME_BTN);
            LED_ON(TOPPING_STATION);
            StationLEDState = true;
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);

            // print station message to LED Display
            print.EventParam = ToppingMessage;
            PostMSG_Service(print);
            ES_Timer_InitTimer(TOPPING_SERVICE_TIMER, SEVEN_SEC); // wait 3 sec before showing sequence
            if(NewSequence){ // may not be necessary
              srand(ES_Timer_GetTime()); // seed with the time the player pressed start so each game differs
              ToppingSequence();
              NewSequence = false;
            }
            CurrentState = ShowingSequence;
            DB_printf("\rWelcome button pressed, moving to ShowingSequence\r\n");

            //start global timer
            StartTime = ES_Timer_GetTime();
            ES_Timer_InitTimer(GLOBAL_TIMER, CHECK_TIME);

          }
        break;
      }
    break;

    case ShowingSequence:
      // DB_printf("\rCurrentState = ShowingSequence\r\n");
      switch(ThisEvent.EventType)
      {
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(TOPPING_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
          if (ThisEvent.EventParam == TOPPING_SERVICE_TIMER){
            TimeoutCount = 0;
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
                sequenceIndex = 0; // reset for next shwoing
                CurrentState = ReadingSequence;
                DB_printf("\rFinished showing sequence, moving to ReadingSequence\r\n");
                break;
              }

              else {
                ES_Timer_InitTimer(TOPPING_SERVICE_TIMER, TOPPING_FLASH_TIME);
              }
            }
          }
        break;
        case ES_BTN_RELEASED: //does this need to be here?
          // turn off the LED if the player pressed the wrong button, prompting the movement back to ShowingSequence
          if (ThisEvent.EventParam != WELCOME){
            TimeoutCount = 0;
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
        break;
      }
    break;

    case ReadingSequence:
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
            TimeoutCount = 0;
            LED_ON(ThisEvent.EventParam+BUTTON_ENUM_2_LED_ENUM);
          }
          if (ThisEvent.EventParam == (toppingArray[toppingCount]-3)) //shift from LED pin to button pins (1-3)
          {
            toppingCount++;
            DB_printf("\rCorrect button pressed, Count = %d\r\n", toppingCount);
            if (toppingCount >= TOPPING_SUCCESS) {
              DB_printf("\rSequence completed successfully!\r\n");

              /*
              for (int i = 0; i < TOPPING_SUCCESS; i++) {
                LED_OFF(toppingArray[i]); //make sure all button LEDs are off for this station
              } */
              
              ES_Timer_InitTimer(CookingService_timer, SEVEN_SEC); //3 sec delay
              CurrentState = PotIdle;
              DB_printf("\rMoving to PotIdle\r\n");

              //reset for next round
              toppingCount = 0;
              NewSequence = true; // generate new sequence next time you enter showing sequence
              // print cooking messsage
              print.EventParam = CookingMessage;
              PostMSG_Service(print);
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
            // sequenceIndex = 0;
            ToppingLEDon = false;
            // the replay is driven by this timer, so it must be restarted
            ES_Timer_InitTimer(TOPPING_SERVICE_TIMER, ONE_SEC);
            ES_Event_t NewEvent = {ES_VIBE_ON, 1};
            PostVibeService(NewEvent);
          }
        break;
        case ES_BTN_RELEASED:
          // turn off the LED of whichever button was released, regardless of
          // what ActiveButton currently holds (it may have been overwritten
          // by a later press while this one was still held)
          if (ThisEvent.EventParam != WELCOME){
            TimeoutCount = 0;
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
          DB_printf("\rButton LED turned off from ReadingSequence\r\n");
        break;
      }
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

          if (ThisEvent.EventParam == CookingService_timer) {
            CurrentState = PotTracking;
            DB_printf("\rMoving to PotTracking\r\n");
            StartRound(); // start first round
          }

        break;
        
        case ES_BTN_RELEASED:
          // turn off the LED of whichever button was released, regardless of
          // what ActiveButton currently holds (it may have been overwritten
          // by a later press while this one was still held)
          if (ThisEvent.EventParam != WELCOME){
            TimeoutCount = 0;
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
          DB_printf("\rButton LED turned off from PotIdle\r\n");
        break;
      }
      /*
      CurrentState = PotTracking;
      DB_printf("\rMoving to PotTracking\r\n");
      StartRound(); // start first round
      */
    
    break;

    case PotTracking:
      switch (ThisEvent.EventType) {
        
        case ES_POT_MOVED:
          TimeoutCount = 0;
          lastZone = currentZone;
          currentZone = UpdateZone(ThisEvent.EventParam);
          if (roundActive && (currentZone == targetZone) && (lastZone != targetZone)) {
            ES_Timer_InitTimer(Cooking_Dwell_Timer, DWELL_TIME); //just entered target zone: start dwell
            DB_printf("\rCooking\r\n");
          }
          else if ((currentZone != targetZone) && (lastZone == targetZone)) {
            ES_Timer_StopTimer(Cooking_Dwell_Timer); //left target zone: cancel dwell
          }
          break;

        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(COOKING_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
          else if (ThisEvent.EventParam == Cooking_Dwell_Timer)
          {
            if (roundActive && (currentZone == targetZone)) {
              DB_printf("Cooking done in zone %d\r\n", currentZone);
              EndRound(true); //held in target zone for DWELL_TIME, so count as a hit
            }
          }

          else if (ThisEvent.EventParam == CookingService_timer)
          {
            // DB_printf("ES_TIMEOUT received from Timer %d in PotTracking %d\r\n", ThisEvent.EventParam, MyPriority);
            if (roundActive) {
              EndRound(false); //miss
            }
          }
          
          break;

        case ES_BTN_RELEASED:
          // turn off the LED of whichever button was released, regardless of
          // what ActiveButton currently holds (it may have been overwritten
          // by a later press while this one was still held)
          if (ThisEvent.EventParam != WELCOME){
            TimeoutCount = 0;
            LED_OFF(ThisEvent.EventParam + BUTTON_ENUM_2_LED_ENUM);
          }
          DB_printf("\rButton LED turned off from PotTracking\r\n");
        break;
        
      }
      break;  

    break;

    case CheckDecibel:
      // MIC_TIMER now started at the end of EndRound() in PotTracking state
      switch (ThisEvent.EventType)  {
        
        case ES_TIMEOUT:   // re-start timer & announce
          if (ThisEvent.EventParam == CookingService_timer) { //using cookingservice timer once as a 3s delay
            ES_Timer_InitTimer(MIC_TIMER, HUND_SEC);
            ES_Event_t NewEvent = {ES_EVENT_MIC, 1};
            PostFSM(NewEvent);
          }
          /*
          if (ThisEvent.EventParam == MIC_TIMER) {
            ES_Timer_InitTimer(MIC_TIMER, HUND_SEC);
            ES_Event_t NewEvent = {ES_EVENT_MIC, 1};
            PostFSM(NewEvent);
          }
          */
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(YES_CHEF_STATION);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
        break;

        case ES_EVENT_MIC:
        {
            //Read analog input from the microphone
            DB_printf("ES_EVENT_MIC state");
            ADC_MultiRead(micVolt);
            avgArray[avgIndex] = micVolt[0];
            avgIndex++;
            DB_printf("avgIndex = %d\n\r" ,avgIndex);
            if (avgIndex == 50){
              ES_Event_t NewEvent = {ES_EVENT_AVG, 1};
              avgIndex = 0;
              min = 1032;
              max = 0;
              PostFSM(NewEvent);
              DB_printf("ES_EVENT_AVG event posted\n\r");
            }
            else{
              ES_Event_t NewEvent = {ES_EVENT_MIC, 1};
              PostFSM(NewEvent);
            }
        }
        break;

        case ES_EVENT_AVG:
        {
          //DB_printf("First Index: %d\r\n", avgArray[0]);
          DB_printf("ES_EVENT_AVG state\n\r");
          for (int32_t ii = 0; ii<50; ii++){
            //sum += avgArray[ii];
            if (avgArray[ii]<min){
              min = avgArray[ii];
            }
            if (avgArray[ii]>max){
              max = avgArray[ii];
            }
            avgArray[ii] = 0;
          }
          magnitude = max - min;
          DB_printf("Printing statement: %d\r\n", magnitude);

          if(magnitude > 300){
            ES_Event_t NewEvent = {ES_EVENT_YESCHEF, 1};
            PostFSM(NewEvent);
          }
          //added
          else {
            DB_printf("You failed the Yes Chef test - try again!\n");
            ES_Event_t NewEvent = {ES_VIBE_ON, 1}; //turn vibe motor on for incorrect
            PostVibeService(NewEvent);
            NewEvent.EventType = ES_EVENT_MIC;
            PostFSM(NewEvent);
            if(print.EventParam != LouderMessage){
              print.EventParam = LouderMessage;
              PostMSG_Service(print);
            }
            ES_Timer_InitTimer(MIC_TIMER, HUND_SEC); //restart timer to read mic input
          }
        }
        break;

        case ES_EVENT_YESCHEF:
        {
          DB_printf("You passed the Yes Chef test - great pizza!\n");
          // DB_printf("Moving to GameComplete\n");
          LED_OFF(YES_CHEF_STATION);
          CurrentState = GameComplete;
          Complete = true;
          print.EventParam = CompletionMessage;
          PostMSG_Service(print);
          TimeoutCount = 0;
          // ES_Timer_StopTimer(GLOBAL_TIMER); // stop incrementing the game time
          ES_Timer_StopTimer(STATION_LED_TIMER);
          ES_Timer_StopTimer(MIC_TIMER); //stop mic timer

          ES_Event_t NewEvent = {ES_MOTOR_ON, 1};
          PostTREATService(NewEvent); //turn servo motor on
          ServoDone = false;
          DB_printf("Time it took to make a pizza: %d\r\n", RunTime);
        }
      }
      break;
      
    break;

    case GameComplete:
    {
      switch (ThisEvent.EventType) {
        case ES_IR_DETECTED:
        {
          ES_Event_t NewEvent = {ES_MOTOR_WAITING, 1};
          ServoDone = true;
          PostTREATService(NewEvent);
          // flash welcome button
          LED_ON(WELCOME_BTN);
          StationLEDState = true;
          ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
        }
        break;
        case ES_TIMEOUT:
          if(ThisEvent.EventParam == STATION_LED_TIMER){
            ToggleStationLED(WELCOME_BTN);
            ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
          }
        break;
        case ES_BTN_RELEASED: // same as in Wait2Start
          if(ThisEvent.EventParam == WELCOME){
            if(ServoDone)
            {
              CurrentState = InitPState;
              ES_Event_t InitEvent = {ES_INIT, 0};
              PostFSM(InitEvent);
            }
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

static void ToppingSequence(void) {
  int min = 4, max = 6; //pins for LEDs on BTNs
  for (int i = 0; i < TOPPING_SUCCESS; i++) {
    toppingArray[i] = (rand() % (max - min + 1)) + min; //rand num between 4 and 6
    printf("%d ", toppingArray[i]);
  }
  printf("\r\n");
}

 //Cooking station
static void PotChecker_Init(void)
{
  uint32_t adc[2]; // [0] = mic (AN5), [1] = pot (AN9)
  ADC_MultiRead(adc);                     //read
  currentPotPosition = (int32_t)adc[1];
  lastPotPosition = currentPotPosition;
}

bool Check4PotMoved(void)
{
  uint32_t adc[2]; // [0] = mic (AN5), [1] = pot (AN9)
  ADC_MultiRead(adc);

  // store the new reading (filtered) before comparing
  //currentPotPosition += ((int32_t)adc[0] - currentPotPosition) >> FILTER_SHIFT;
  currentPotPosition += ((int32_t)adc[1] - currentPotPosition);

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
  /*
  int lo = currentZone * ZONE_WIDTH;
  int hi = lo + ZONE_WIDTH;
  
  if ((int)v < lo - ZONE_HYST || (int)v >= hi + ZONE_HYST)
  {
    return Zone(v);
  }*/

  //New code:
  //This returns the current zone the potentiometer is in after update.
  //Hard code new zone ranges
  int range = 15;
  int z1lo = 0;
  int z1hi = 50;
  int z2lo = 230 - range; //Offset this state down from 256 to 230
  int z2hi = 230 + range; //Offset this state down from 256 to 230
  int z3lo = 512 - range;
  int z3hi = 512 + range;
  int z4lo = 778 - range; //Offset this state down from 768 to 748
  int z4hi = 778 + range; //Offset this state down from 768 to 748
  int z5lo = 1023 - range;
  int z5hi = 1023;

  if ((int)v <= z1hi && (int)v >= z1lo){
    currentZone = 0;
  }
    if ((int)v <= z2hi && (int)v >= z2lo){
    currentZone = 1;
  }
    if ((int)v <= z3hi && (int)v >= z3lo){
    currentZone = 2;
  }
    if ((int)v <= z4hi && (int)v >= z4lo){
    currentZone = 3;
  }
    if ((int)v <= z5hi && (int)v >= z5lo){
    currentZone = 4;
  }
  else{
    currentZone = currentZone;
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
  DB_printf("\r Target Zone = %d\r\n", targetZone); //test
  ES_Timer_InitTimer(CookingService_timer, COOKING_TIME);
 
}

static void EndRound(bool hit)
{
  roundActive = false;
  ES_Timer_StopTimer(CookingService_timer);
  ES_Timer_StopTimer(Cooking_Dwell_Timer);
  LED_OFF(targetZone+7); //offset for shift register assignment
  //roundCount++;
 
  if (hit == true) {
    cookCount++;
    DB_printf("\rhit.  count = %d\r\n", cookCount); //test
  }
  
  else if (hit == false) {
    DB_printf("\r miss.  count = %d\r\n", cookCount); //test
    ES_Event_t NewEvent = {ES_VIBE_ON, 1}; //turn vibe motor on for incorrect
    PostVibeService(NewEvent);
  }
 
  if (cookCount >= COOKING_SUCCESS)
  {
    DB_printf("\r Success. Moving to CheckDecibel  count = %d\r\n", cookCount); //test
    CurrentState = CheckDecibel;
    TimeoutCount = 0;

    // print yes chef message
    print.EventParam = YesChefMessage;
    PostMSG_Service(print);

    // change station LED
    LED_OFF(COOKING_STATION);
    LED_ON(YES_CHEF_STATION);
    StationLEDState = true;
    ES_Timer_InitTimer(STATION_LED_TIMER, ONE_SEC);
    ES_Timer_InitTimer(CookingService_timer, TWO_SEC); //using cooking service timer as a 3s delay

    //ES_Timer_InitTimer(MIC_TIMER, HUND_SEC); // start sampling the mic
  }
  else
  {
    StartRound();
  }
}

bool Check4IRSensor(void) {
  
  bool ReturnVal = false;
  bool currentIRState = PORTBbits.RB12;

  if (currentIRState != lastIRState) {
  
    ES_Event_t NewEvent;
    if (currentIRState == 0) {
      NewEvent.EventType = ES_IR_DETECTED;
      // DB_printf("ES_IR_DETECTED in Check4IRSensor\r\n");
    }
    
    else {
      NewEvent.EventType = ES_IR_NOT_DETECTED;
      // DB_printf("ES_IR_NOT_DETECTED in Check4IRSensor\r\n");
    }
    NewEvent.EventParam = currentIRState;
    PostFSM(NewEvent);
    
    ReturnVal = true;
  }
  lastIRState = currentIRState;
  return ReturnVal;

}

/****************************************************************************
 Function
     ResetGame

 Description
     Resets LEDs, timers, and variables

****************************************************************************/
static void ResetGame() {
  // initialize time count
  RunTime = 0;
  TimeoutCount = 0;
  Complete = false;

  // initialize topping sequence variables
  NewSequence = true;
  sequenceIndex = 0;
  toppingCount = 0;
  ToppingLEDon = false;

  // initialize cooking service variables
  roundActive = false;

  // servo
  ServoDone = false;

  // turn off LEDs
  for(uint8_t i = TOPPING_STATION; i < NUM_SHIFTREG_LEDS; i++){
    LED_OFF(i);
  }

  // stop timers
  ES_Timer_StopTimer(STATION_LED_TIMER);
  ES_Timer_StopTimer(TOPPING_SERVICE_TIMER);
  ES_Timer_StopTimer(CookingService_timer);
  ES_Timer_StopTimer(Cooking_Dwell_Timer);
  ES_Timer_StopTimer(MIC_TIMER);
  ES_Timer_StopTimer(GLOBAL_TIMER);
  
}