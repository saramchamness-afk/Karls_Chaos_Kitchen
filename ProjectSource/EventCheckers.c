/****************************************************************************
 Module
   EventCheckers.c

 Revision
   1.0.1

 Description
   This is the sample for writing event checkers along with the event
   checkers used in the basic framework test harness.

 Notes
   Note the use of static variables in sample event checker to detect
   ONLY transitions.

 History
 When           Who     What/Why
 -------------- ---     --------
 08/06/13 13:36 jec     initial version
****************************************************************************/

// this will pull in the symbolic definitions for events, which we will want
// to post in response to detecting events
#include "ES_Configure.h"
// This gets us the prototype for ES_PostAll
#include "ES_Framework.h"
// this will get us the structure definition for events, which we will need
// in order to post events in response to detecting events
#include "ES_Events.h"
// if you want to use distribution lists then you need those function
// definitions too.
#include "ES_PostList.h"
// This include will pull in all of the headers from the service modules
// providing the prototypes for all of the post functions
#include "ES_ServiceHeaders.h"
// this test harness for the framework references the serial routines that
// are defined in ES_Port.c
#include "ES_Port.h"
// include our own prototypes to insure consistency between header &
// actual functionsdefinition
#include "EventCheckers.h"
#include "BTN_HAL.h"

/*---------------------------- Module Variables ---------------------------*/
static bool  WelcomeButtonLastState;
static bool  RedButtonLastState;
static bool  YellowButtonLastState;
static bool  GreenButtonLastState;

// This is the event checking function sample. It is not intended to be
// included in the module. It is only here as a sample to guide you in writing
// your own event checkers
#if 0
/****************************************************************************
 Function
   Check4Lock
 Parameters
   None
 Returns
   bool: true if a new event was detected
 Description
   Sample event checker grabbed from the simple lock state machine example
 Notes
   will not compile, sample only
 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool Check4Lock(void)
{
  static uint8_t  LastPinState = 0;
  uint8_t         CurrentPinState;
  bool            ReturnVal = false;

  CurrentPinState = LOCK_PIN;
  // check for pin high AND different from last time
  // do the check for difference first so that you don't bother with a test
  // of a port/variable that is not going to matter, since it hasn't changed
  if ((CurrentPinState != LastPinState) &&
      (CurrentPinState == LOCK_PIN_HI)) // event detected, so post detected event
  {
    ES_Event ThisEvent;
    ThisEvent.EventType   = ES_LOCK;
    ThisEvent.EventParam  = 1;
    // this could be any of the service post functions, ES_PostListx or
    // ES_PostAll functions
    ES_PostAll(ThisEvent);
    ReturnVal = true;
  }
  LastPinState = CurrentPinState; // update the state for next time

  return ReturnVal;
}

#endif

/****************************************************************************
 Function
   InitEventCheckers
 Parameters
   None
 Returns
   None
 Description
   Initializes last state variables for the buttons to allow for rise and
   fall detection
****************************************************************************/
void InitEventCheckers(void)
{
  WelcomeButtonLastState = ReadButtonInputPin(WELCOME);
  RedButtonLastState = ReadButtonInputPin(RED);
  YellowButtonLastState = ReadButtonInputPin(YEL);
  GreenButtonLastState = ReadButtonInputPin(GRN);
}

/****************************************************************************
 Function
   Check4Keystroke
 Parameters
   None
 Returns
   bool: true if a new key was detected & posted
 Description
   checks to see if a new key from the keyboard is detected and, if so,
   retrieves the key and posts an ES_NewKey event to TestHarnessService0
 Notes
   The functions that actually check the serial hardware for characters
   and retrieve them are assumed to be in ES_Port.c
   Since we always retrieve the keystroke when we detect it, thus clearing the
   hardware flag that indicates that a new key is ready this event checker
   will only generate events on the arrival of new characters, even though we
   do not internally keep track of the last keystroke that we retrieved.
 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool Check4Keystroke(void)
{
  if (IsNewKeyReady())   // new key waiting?
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_NEW_KEY;
    ThisEvent.EventParam  = GetNewKey();
    ES_PostAll(ThisEvent);
    return true;
  }
  return false;
}

/****************************************************************************
 Function
   CheckWelcomeButton
 Parameters
   None
 Returns
   bool: true if a rising or falling edge on the welcome button was detected & posted
 Description
   checks for a rising or falling edge on the welcome button, if detected,
   retrieves the key and posts an ES_RISE or ES_FALL event to Debounce_Service
 Notes

 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool CheckWelcomeButton(void)
{
  bool WelcomeButtonCurrentState;
  bool ReturnVal = false;

  WelcomeButtonCurrentState = ReadButtonInputPin(WELCOME);
  if ((WelcomeButtonCurrentState != WelcomeButtonLastState) && (WelcomeButtonCurrentState == PIN_HI)) // check for pin high AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_RISE;
    ThisEvent.EventParam  = WELCOME;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  else if ((WelcomeButtonCurrentState != WelcomeButtonLastState) && (WelcomeButtonCurrentState == PIN_LO)) // check for pin low AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_FALL;
    ThisEvent.EventParam  = WELCOME;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  WelcomeButtonLastState = WelcomeButtonCurrentState; // update the state for next time

  return ReturnVal;
}


/****************************************************************************
 Function
   CheckRedButton
 Parameters
   None
 Returns
   bool: true if a rising or falling edge on the red button was detected & posted
 Description
   checks for a rising or falling edge on the red button, if detected,
   retrieves the key and posts an ES_RISE or ES_FALL event to Debounce_Service
 Notes

 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool CheckRedButton(void)
{
  bool RedButtonCurrentState;
  bool ReturnVal = false;

  RedButtonCurrentState = ReadButtonInputPin(RED);
  if ((RedButtonCurrentState != RedButtonLastState) && (RedButtonCurrentState == PIN_HI)) // check for pin high AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_RISE;
    ThisEvent.EventParam  = RED;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  else if ((RedButtonCurrentState != RedButtonLastState) && (RedButtonCurrentState == PIN_LO)) // check for pin low AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_FALL;
    ThisEvent.EventParam  = RED;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  RedButtonLastState = RedButtonCurrentState; // update the state for next time

  return ReturnVal;
}


/****************************************************************************
 Function
   CheckYellowButton
 Parameters
   None
 Returns
   bool: true if a rising or falling edge on the yellow button was detected & posted
 Description
   checks for a rising or falling edge on the yellow button, if detected,
   retrieves the key and posts an ES_RISE or ES_FALL event to Debounce_Service
 Notes

 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool CheckYellowButton(void)
{
  bool YellowButtonCurrentState;
  bool ReturnVal = false;

  YellowButtonCurrentState = ReadButtonInputPin(YEL);
  if ((YellowButtonCurrentState != YellowButtonLastState) && (YellowButtonCurrentState == PIN_HI)) // check for pin high AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_RISE;
    ThisEvent.EventParam  = YEL;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  else if ((YellowButtonCurrentState != YellowButtonLastState) && (YellowButtonCurrentState == PIN_LO)) // check for pin low AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_FALL;
    ThisEvent.EventParam  = YEL;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  YellowButtonLastState = YellowButtonCurrentState; // update the state for next time

  return ReturnVal;
}


/****************************************************************************
 Function
   CheckGreenButton
 Parameters
   None
 Returns
   bool: true if a rising or falling edge on the green button was detected & posted
 Description
   checks for a rising or falling edge on the green button, if detected,
   retrieves the key and posts an ES_RISE or ES_FALL event to Debounce_Service
 Notes

 Author
   J. Edward Carryer, 08/06/13, 13:48
****************************************************************************/
bool CheckGreenButton(void)
{
  bool GreenButtonCurrentState;
  bool ReturnVal = false;

  GreenButtonCurrentState = ReadButtonInputPin(GRN);
  if ((GreenButtonCurrentState != GreenButtonLastState) && (GreenButtonCurrentState == PIN_HI)) // check for pin high AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_RISE;
    ThisEvent.EventParam  = GRN;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  else if ((GreenButtonCurrentState != GreenButtonLastState) && (GreenButtonCurrentState == PIN_LO)) // check for pin low AND different from last time
  {
    ES_Event_t ThisEvent;
    ThisEvent.EventType   = ES_BTN_FALL;
    ThisEvent.EventParam  = GRN;
    PostDebounce_Service(ThisEvent); // this could be any of the service post functions, ES_PostListx or ES_PostAll functions
    ReturnVal = true;
  }

  GreenButtonLastState = GreenButtonCurrentState; // update the state for next time

  return ReturnVal;
}