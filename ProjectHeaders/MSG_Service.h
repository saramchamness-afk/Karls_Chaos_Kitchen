/****************************************************************************

  Header file for Test Harness Service1
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef MSG_SERVICE_H
#define MSG_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

#include "ES_Events.h"
#include "ES_Port.h"                // needed for definition of REENTRANT

// enums
typedef enum
{
  WelcomeMessage,
  ToppingMessage,
  CookingMessage,
  YesChefMessage,
  LouderMessage,
  CompletionMessage,
  TimeoutMessage
}Message_t;

// Public Function Prototypes

bool InitMSG_Service(uint8_t Priority);
bool PostMSG_Service(ES_Event_t ThisEvent);
ES_Event_t RunMSG_Service(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */

