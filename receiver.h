
/*
 * Cross Layer Network Protocol Design and Simulation 
 * 
 * COE 4DK4 Lab 5
 * 
 */

/*******************************************************************************/

#ifndef _RECEIVER_H_
#define _RECEIVER_H_

/*******************************************************************************/

#include "main.h"

/*******************************************************************************/

/*
 * Function prototypes
 */

long int
schedule_data_arrival_event(Simulation_Run_Ptr, Time, void *);

void
data_arrival_event(Simulation_Run_Ptr, void *);

/*******************************************************************************/

#endif /* receiver.h */
