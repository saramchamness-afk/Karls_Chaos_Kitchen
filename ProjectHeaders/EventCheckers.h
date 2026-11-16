/****************************************************************************
 Module
     EventCheckers.h
 Description
     header file for the event checking functions
 Notes

 History
 When           Who     What/Why
 -------------- ---     --------
 10/18/15 11:50 jec      added #include for stdint & stdbool
 08/06/13 14:37 jec      started coding
*****************************************************************************/

#ifndef EventCheckers_H
#define EventCheckers_H

// the common headers for C99 types
#include <stdint.h>
#include <stdbool.h>

// prototypes for event checkers

void InitEventCheckers(void);
bool Check4Keystroke(void);
bool CheckWelcomeButton(void);
bool CheckRedButton(void);
bool CheckYellowButton(void);
bool CheckGreenButton(void);
bool Check4PotMoved(void);
bool Check4IRSensor(void);

#endif /* EventCheckers_H */
