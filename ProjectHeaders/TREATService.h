/****************************************************************************

  Header file for TREAT service
  based on the Gen 2 Events and Services Framework

 ****************************************************************************/

#ifndef TREATService_H
#define TREATService_H
//added
#include "ES_Events.h"
#include "ES_Types.h"
#include <stdbool.h> 
//#include "../FrameworkHeaders/ES_Configure.h"
//#include "../FrameworkHeaders/ES_Types.h"


// Public Function Prototypes

bool InitTREATService(uint8_t Priority);
bool PostTREATService(ES_Event_t ThisEvent);
ES_Event_t RunTREATService(ES_Event_t ThisEvent);

#endif /* ServTemplate_H */

