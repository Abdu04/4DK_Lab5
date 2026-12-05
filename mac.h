
/*
 * Cross Layer Network Protocol Design and Simulation 
 * 
 * COE 4DK4 Lab 5
 * 
 */

/*******************************************************************************/

#ifndef _MAC_H_
#define _MAC_H_

/*******************************************************************************/

#include "main.h"

/*******************************************************************************/

/*
 * Function prototypes
 */

Time
minislot_start_time(Simulation_Run_Data_Ptr, long int);

Time
mac_align_time(Simulation_Run_Data_Ptr, Time);

void
mac_check_need(Simulation_Run_Ptr, Link_Ptr);

long int
schedule_minislot_event(Simulation_Run_Ptr, Time);

void
minislot_event(Simulation_Run_Ptr, void *);

long int
schedule_data_slot_event(Simulation_Run_Ptr, Time, void *);

void
data_slot_event(Simulation_Run_Ptr, void *);

/*******************************************************************************/

#endif /* mac.h */
