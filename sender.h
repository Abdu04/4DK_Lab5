
/*
 * Cross-Layer Simulation of ARQ over a Reservation-Based MAC
 *
 * COE 4DK4 Lab 5
 *
 * Built on the Simlib simulation library,
 * Copyright (C) 2014 Terence D. Todd Hamilton, Ontario, CANADA
 * todd@mcmaster.ca
 *
 */

/*******************************************************************************/

#ifndef _SENDER_H_
#define _SENDER_H_

/*******************************************************************************/

#include "main.h"

/*******************************************************************************/

/*
 * Function prototypes
 */

int
sender_has_eligible_frame(Simulation_Run_Data_Ptr, Link_Ptr);

int
sender_transmit_in_slot(Simulation_Run_Ptr, Link_Ptr);

long int
schedule_transmission_end_event(Simulation_Run_Ptr, Time, void *);

void
transmission_end_event(Simulation_Run_Ptr, void *);

long int
schedule_timeout_event(Simulation_Run_Ptr, Time, void *);

void
timeout_event(Simulation_Run_Ptr, void *);

long int
schedule_ack_arrival_event(Simulation_Run_Ptr, Time, void *);

void
ack_arrival_event(Simulation_Run_Ptr, void *);

/*******************************************************************************/

#endif /* sender.h */
