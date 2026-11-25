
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

#include "simlib.h"
#include "main.h"
#include "sender.h"
#include "receiver.h"
#include "cleanup.h"

/*******************************************************************************/

void
cleanup (Simulation_Run_Ptr simulation_run)
{
  Simulation_Run_Data_Ptr data;
  Event_Container_Ptr container;
  int i;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  /* Clean out the frames and ACKs that are still on the channels.
     Timeout and data slot events point into the link data, which is
     freed below, and minislot events have no attachment. */
  while (simulation_run->eventlist->size > 0) {
    container = simulation_run->eventlist->front_ptr;

    if (container->event.function == transmission_end_event ||
	container->event.function == data_arrival_event ||
	container->event.function == ack_arrival_event) {
      xfree(container->event.attachment);
    }
    simulation_run_deschedule_event(simulation_run, container->event_id);
  }

  /* Clean out the senders and the receivers. */
  for(i=0; i<NUMBER_OF_LINKS; i++) {
    xfree(data->links[i].send_window);
    xfree(data->links[i].rcv_window);
  }

  /* Clean out the reservation channel. */
  xfree(data->reservation_channel);

  /* Clean up the simulation_run. */
  simulation_run_free_memory(simulation_run);
}
