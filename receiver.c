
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

/*
 * ARQ receiver of one link, unchanged from Lab 4 except that each link
 * has its own receiver. ACKs use a separate, dedicated reverse channel
 * for each receiver, so they are sent without contention.
 */

/*******************************************************************************/

#include <stdio.h>
#include "output.h"
#include "sender.h"
#include "mac.h"
#include "receiver.h"

/*******************************************************************************/

long int
schedule_data_arrival_event(Simulation_Run_Ptr simulation_run,
			    Time event_time,
			    void * packet)
{
  Event event;

  event.description = "Data Frame Arrival";
  event.function = data_arrival_event;
  event.attachment = packet;

  return simulation_run_schedule_event(simulation_run, event, event_time);
}

/*******************************************************************************/

/*
 * A data frame has arrived at the receiver of its link. With
 * probability pd it is in error and is discarded without returning an
 * ACK. Otherwise the receiver processes it and returns an ACK, which is
 * lost with probability pa. ACK transmission time is neglected so the
 * ACK reaches the sender one propagation delay later.
 */

void
data_arrival_event(Simulation_Run_Ptr simulation_run, void * packet)
{
  Packet_Ptr this_packet;
  Ack_Ptr new_ack;
  Link_Ptr link;
  long int seq, ack_seq;
  int * received;
  Simulation_Run_Data_Ptr data;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  this_packet = (Packet_Ptr) packet;
  link = data->links + this_packet->link;
  seq = this_packet->seq;
  xfree((void *) this_packet);

  /* Data frame error. */
  if(uniform_generator() < data->parameters.pd) {
    trace(simulation_run, "LINK %d RECEIVER frame %ld is in ERROR, "
	  "discarded, no ACK", link->id, seq);
    return;
  }

  if(seq < link->rcv_base) {

    /* Duplicate of a frame that was already delivered. ACK it again. */
    ack_seq = seq;
    trace(simulation_run, "LINK %d RECEIVER frame %ld is a duplicate, "
	  "discarded", link->id, seq);

  } else if(seq < link->rcv_base + data->parameters.wr) {

    /* The frame is inside the receive window. Accept it. */
    ack_seq = seq;
    received = link->rcv_window + (seq % data->parameters.wr);

    if(*received) {
      trace(simulation_run, "LINK %d RECEIVER frame %ld is a duplicate, "
	    "discarded", link->id, seq);
    } else {
      *received = 1;
      trace(simulation_run, "LINK %d RECEIVER frame %ld accepted "
	    "(receive window %ld to %ld)", link->id, seq, link->rcv_base,
	    link->rcv_base + data->parameters.wr - 1);
    }

    /* Deliver in-order frames and slide the receive window. */
    received = link->rcv_window + (link->rcv_base % data->parameters.wr);

    while(*received) {
      *received = 0;
      trace(simulation_run, "LINK %d RECEIVER frame %ld delivered",
	    link->id, link->rcv_base);

      link->rcv_base++;
      link->number_of_frames_delivered++;
      data->number_of_frames_delivered++;

      received = link->rcv_window + (link->rcv_base % data->parameters.wr);
    }

  } else {

    /* The frame is beyond the receive window. Discard it. */
    ack_seq = -1;
    trace(simulation_run, "LINK %d RECEIVER frame %ld is outside the "
	  "receive window %ld to %ld, discarded", link->id, seq,
	  link->rcv_base, link->rcv_base + data->parameters.wr - 1);
  }

  /* ACK error. */
  if(uniform_generator() < data->parameters.pa) {
    trace(simulation_run, "LINK %d RECEIVER sends ACK (RN=%ld, seq=%ld), "
	  "ACK is LOST", link->id, link->rcv_base, ack_seq);
    return;
  }

  new_ack = (Ack_Ptr) xmalloc(sizeof(Ack));
  new_ack->link = link->id;
  new_ack->rn = link->rcv_base;
  new_ack->seq = ack_seq;

  trace(simulation_run, "LINK %d RECEIVER sends ACK (RN=%ld, seq=%ld)",
	link->id, new_ack->rn, new_ack->seq);

  schedule_ack_arrival_event(simulation_run,
			     mac_align_time(data,
			       simulation_run_get_time(simulation_run) +
			       PROPAGATION_DELAY),
			     (void *) new_ack);
}
