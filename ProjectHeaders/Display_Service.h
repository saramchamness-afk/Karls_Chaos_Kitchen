/****************************************************************************

  Header file for Test Harness Service1
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef DISPLAY_SERVICE_H
#define DISPLAY_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitDisplay_Service(uint8_t Priority);
bool PostDisplay_Service(ES_Event_t ThisEvent);
ES_Event_t RunDisplay_Service(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */

