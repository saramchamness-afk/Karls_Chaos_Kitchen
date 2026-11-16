/****************************************************************************

  Header file for Time Display Service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef TIME_DISPLAY_SERVICE_H
#define TIME_DISPLAY_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT

// enums

// Public Function Prototypes

bool Init_Time_Display_Service(uint8_t Priority);
bool Post_Time_Display_Service(ES_Event_t ThisEvent);
ES_Event_t Run_Time_Display_Service(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */

