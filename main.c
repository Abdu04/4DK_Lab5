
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

#include <stdlib.h>
#include <stdio.h>
#include "output.h"
#include "simparameters.h"
#include "cleanup.h"
#include "sender.h"
#include "mac.h"
#include "experiments.h"
#include "main.h"

/*******************************************************************************/

/*
 * Do one simulation run of two ARQ links that share the forward data
 * channel through the reservation MAC, and return the results. The
 * random number generator must already be seeded. If trace_file is
 * not NULL an event trace is written to it.
 */

Sim_Results
simulation_run_arq_mac(Arq_Parameters parameters, Mac_Parameters mac,
		       FILE * trace_file)
{
  Simulation_Run_Ptr simulation_run;
  Simulation_Run_Data data;
  Sim_Results results;
  Link_Ptr link;
  long int transmissions = 0, delivered = 0, reservations = 0;
  long int unused = 0, collisions = 0;
  Time access_delay = 0.0, end_time;
  int i;

  /* Create a new simulation_run. This gives a clock and
     eventlist. Clock time is set to zero. */
  simulation_run = (Simulation_Run_Ptr) simulation_run_new();

  /* Add our data definitions to the simulation_run. */
  simulation_run_set_data(simulation_run, (void *) & data);

  /* Initialize the MAC, the links and the statistics. */
  data.parameters = parameters;
  data.mac = mac;
  data.minislot_duration = PACKET_XMT_TIME / mac.minislots_per_frame;
  data.reservation_channel = channel_new();
  data.current_minislot = -1;
  data.data_channel_free_time = 0.0;
  data.number_of_frames_delivered = 0;
  data.number_of_links_completed = 0;
  data.trace_file = trace_file;

  for(i=0; i<NUMBER_OF_LINKS; i++) {
    link = data.links + i;

    link->id = i;
    link->send_base = 0;
    link->next_seq = 0;
    link->send_window = (Sender_Slot_Ptr) xcalloc((unsigned int) parameters.ws,
						  sizeof(Sender_Slot));
    link->rcv_base = 0;
    link->rcv_window = (int *) xcalloc((unsigned int) parameters.wr,
				       sizeof(int));
    link->mac_state = MAC_IDLE;
    link->next_attempt = 0;
    link->collision_count = 0;
    link->requesting = 0;
    link->need_time = 0.0;
    link->slot_start = 0.0;
    link->number_of_transmissions = 0;
    link->number_of_frames_delivered = 0;
    link->number_of_reservations = 0;
    link->number_of_unused_reservations = 0;
    link->number_of_collisions = 0;
    link->accumulated_access_delay = 0.0;
    link->completion_time = -1.0;
  }

  /* At t = 0 both senders have frames to send and start waiting for
     channel access. Minislot 0 starts at t = 0. */
  for(i=0; i<NUMBER_OF_LINKS; i++) {
    mac_check_need(simulation_run, data.links + i);
  }
  schedule_minislot_event(simulation_run, 0.0);

  /* Execute events until we are finished. */
  if(parameters.number_of_frames > 0) {
    /* Finite transfer: run until both senders know that all of their
       frames have been delivered. */
    while(data.number_of_links_completed < NUMBER_OF_LINKS) {
      simulation_run_execute_event(simulation_run);
    }
  } else {
    /* Continuously backlogged links. */
    while(data.number_of_frames_delivered < RUNLENGTH) {
      simulation_run_execute_event(simulation_run);
    }
  }

  /* Collect the results. T is the clock time at the end of the run. */
  end_time = simulation_run_get_time(simulation_run);
  results.end_time = end_time;
  results.efficiency = 0.0;

  for(i=0; i<NUMBER_OF_LINKS; i++) {
    link = data.links + i;

    results.throughput[i] = link->number_of_frames_delivered *
      PACKET_XMT_TIME / end_time;
    results.efficiency += results.throughput[i];
    results.completion_time[i] = link->completion_time;

    transmissions += link->number_of_transmissions;
    delivered += link->number_of_frames_delivered;
    reservations += link->number_of_reservations;
    unused += link->number_of_unused_reservations;
    collisions += link->number_of_collisions;
    access_delay += link->accumulated_access_delay;
  }

  results.attempts_per_frame = (double) transmissions / delivered;
  results.access_delay = access_delay / reservations;
  results.collisions_per_reservation = (double) collisions / reservations;
  results.unused_reservations = (double) unused / reservations;

  /* Clean up memory. */
  cleanup(simulation_run);

  return results;
}

/*******************************************************************************/

/*
 * Usage: arq_mac_sim [part]
 *
 * part is the number of the Lab 4 experiment that is adapted (1, 2, 5
 * or 6). With no argument all of the experiments are run. The results
 * are written to the results directory.
 */

int
main(int argc, char * argv[])
{
  int part = 0;

  if(argc > 1) part = atoi(argv[1]);

  if(part == 0 || part == 1) experiment_part1();
  if(part == 0 || part == 2) experiment_part2();
  if(part == 0 || part == 5) experiment_part5();
  if(part == 0 || part == 6) experiment_part6();

  return 0;
}
