/****************************************************************************

  Header file for vibration service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef VibrationService_H
#define VibrationService_H
//added
#include "ES_Events.h"
#include "ES_Types.h"
#include <stdbool.h> 
//#include "../FrameworkHeaders/ES_Configure.h"
//#include "../FrameworkHeaders/ES_Types.h"


// Public Function Prototypes

bool InitVibeService(uint8_t Priority);
bool PostVibeService(ES_Event_t ThisEvent);
ES_Event_t RunVibeService(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */

