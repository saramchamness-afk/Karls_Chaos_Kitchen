/****************************************************************************

  Header file for template Flat Sate Machine
  based on the Gen2 Events and Services Framework

 ****************************************************************************/

#ifndef FSM_H
#define FSM_H

// Event Definitions
#include "ES_Configure.h" /* gets us event definitions */
#include "ES_Events.h"
#include "ES_Types.h"     /* gets bool type for returns */

// typedefs for the states
// State definitions for use with the query function
typedef enum
{
  InitPState, Wait2Start, Wait4NextTopping, NextTopping,
  Wait4Button, ButtonPress, PotIdle, PotTracking,
  CheckDecibel, ServoOn, GameComplete
}State_t;

// Public Function Prototypes

bool InitFSM(uint8_t Priority);
bool PostFSM(ES_Event_t ThisEvent);
ES_Event_t RunFSM(ES_Event_t ThisEvent);
State_t QuerySM(void);

//cooking station prototypes
bool Check4PotMoved(void);

#endif /* FSM_H */

