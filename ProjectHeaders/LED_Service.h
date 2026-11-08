/****************************************************************************

  Header file for Test Harness Service1
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef LED_SERVICE_H
#define LED_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT
// Public Function Prototypes

bool InitLED_Service(uint8_t Priority);
bool PostLED_Service(ES_Event_t ThisEvent);
ES_Event_t RunLED_Service(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */

