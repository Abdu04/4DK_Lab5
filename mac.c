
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
 * Reservation MAC, adapted from the S-ALOHA packet reservation of Lab 3
 * Part 6.
 *
 * MAC cycle. One cycle is one frame transmission time D. On the
 * separate reservation channel each cycle holds M minislots of length
 * D / M, numbered 0, 1, 2, ... from t = 0. On the forward data
 * channel a data slot lasts D and carries one frame.
 *
 * Requests. A sender that holds no reservation and has an eligible
 * frame (decided by ARQ) sends a request in the first minislot it may
 * use. In the SCHEDULED baseline link 0 uses only the even-numbered
 * minislots and link 1 only the odd-numbered minislots, so requests
 * never collide. In CONTENTION mode either link may use any minislot.
 * If both links send in the same minislot the requests collide, and
 * each sender waits a random number of minislots chosen uniformly from
 * [0, 2^Nc) before its next try (binary exponential backoff, Nc
 * capped at MAX_BACKOFF_EXPONENT). The result of a request is known at
 * the end of its minislot.
 *
 * Data slots. A successful request is assigned the earliest data slot
 * that starts at or after the end of its minislot and after every slot
 * already assigned (FCFS, as in Lab 3 Part 6). One reservation is valid
 * for that single data slot only. A sender holds at most one
 * reservation: it can request again only once its data slot is over.
 * Data slots always start on minislot boundaries.
 */

/*******************************************************************************/

#include <stdio.h>
#include <math.h>
#include "output.h"
#include "sender.h"
#include "mac.h"

/*******************************************************************************/

/* Start time of minislot k. */

Time
minislot_start_time(Simulation_Run_Data_Ptr data, long int k)
{
  return (double) k * PACKET_XMT_TIME / data->mac.minislots_per_frame;
}

/*
 * All of the times in the model are multiples of the minislot length.
 * Times computed by adding delays are snapped back onto the minislot
 * grid so that events which happen at the same instant have exactly
 * the same time. Simultaneous events are then executed in the order in
 * which they were scheduled.
 */

Time
mac_align_time(Simulation_Run_Data_Ptr data, Time t)
{
  long int k;
  Time grid;

  k = (long int) floor(t / data->minislot_duration + 0.5);
  grid = minislot_start_time(data, k);

  if(fabs(t - grid) < 1e-9) return grid;
  return t;
}

/* Can link use minislot k? */

static int
minislot_allowed(Simulation_Run_Data_Ptr data, Link_Ptr link, long int k)
{
  if(k < link->next_attempt) return 0;
  if(data->mac.mode == SCHEDULED && k % NUMBER_OF_LINKS != link->id) return 0;
  return 1;
}

/*******************************************************************************/

/*
 * Called whenever the ARQ state of a link may have changed (start of
 * the run, ACK arrival, timeout, end of a data slot). If the link holds
 * no reservation and ARQ has a frame ready, the link starts waiting
 * for channel access. Its first request goes in the next minislot that
 * it may use.
 */

void
mac_check_need(Simulation_Run_Ptr simulation_run, Link_Ptr link)
{
  Simulation_Run_Data_Ptr data;
  long int k;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  if(link->mac_state != MAC_IDLE) return;
  if(!sender_has_eligible_frame(data, link)) return;

  k = data->current_minislot + 1;
  if(data->mac.mode == SCHEDULED) {
    while(k % NUMBER_OF_LINKS != link->id) k++;
  }

  link->mac_state = MAC_REQUESTING;
  link->need_time = simulation_run_get_time(simulation_run);
  link->collision_count = 0;
  link->next_attempt = k;

  trace(simulation_run, "LINK %d MAC      frame ready, waiting for channel "
	"access (first request in minislot %ld at %.3f ms)", link->id, k,
	minislot_start_time(data, k));
}

/*******************************************************************************/

long int
schedule_minislot_event(Simulation_Run_Ptr simulation_run, Time event_time)
{
  Event event;

  event.description = "Minislot Boundary";
  event.function = minislot_event;
  event.attachment = NULL;

  return simulation_run_schedule_event(simulation_run, event, event_time);
}

/*******************************************************************************/

/* The request of link in minislot k has succeeded. Assign a data slot. */

static void
reservation_success(Simulation_Run_Ptr simulation_run, Link_Ptr link,
		    long int k)
{
  Simulation_Run_Data_Ptr data;
  Time now, slot_start;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);
  now = simulation_run_get_time(simulation_run);

  slot_start = now;
  if(data->data_channel_free_time > slot_start) {
    slot_start = data->data_channel_free_time;
  }
  data->data_channel_free_time =
    mac_align_time(data, slot_start + PACKET_XMT_TIME);

  link->mac_state = MAC_RESERVED;
  link->slot_start = slot_start;
  link->collision_count = 0;

  trace(simulation_run, "LINK %d MAC      request in minislot %ld SUCCEEDS, "
	"assigned data slot %.3f to %.3f ms", link->id, k, slot_start,
	data->data_channel_free_time);

  schedule_data_slot_event(simulation_run, slot_start, (void *) link);
}

/*
 * End of minislot k - 1. Exactly one request means success. Two
 * requests collide and both senders back off.
 */

static void
resolve_requests(Simulation_Run_Ptr simulation_run, long int k)
{
  Simulation_Run_Data_Ptr data;
  Channel_Ptr channel;
  Link_Ptr link;
  int i, nc;
  long int backoff;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);
  channel = data->reservation_channel;

  if(get_channel_state(channel) == COLLISION) {
    trace(simulation_run, "MAC             minislot %ld: %d requests COLLIDE",
	  k - 1, get_transmitting_stn_count(channel));
  }

  for(i=0; i<NUMBER_OF_LINKS; i++) {
    link = data->links + i;
    if(!link->requesting) continue;

    link->requesting = 0;
    decrement_transmitting_stn_count(channel);

    if(get_channel_state(channel) == SUCCESS) {
      reservation_success(simulation_run, link, k - 1);
    } else {
      /* Binary exponential backoff, counted in minislots. */
      link->collision_count++;
      link->number_of_collisions++;

      nc = link->collision_count;
      if(nc > MAX_BACKOFF_EXPONENT) nc = MAX_BACKOFF_EXPONENT;
      backoff = (long int) floor(uniform_generator() * pow(2.0, nc));

      link->next_attempt = k + backoff;

      trace(simulation_run, "LINK %d MAC      collision %d, backs off %ld "
	    "minislot(s), next request in minislot %ld", link->id,
	    link->collision_count, backoff, link->next_attempt);
    }
  }

  set_channel_state(channel, IDLE);
  reset_transmitting_stn_count(channel);
}

/*
 * A minislot boundary. The minislot that just ended is resolved, then
 * the senders that may use the new minislot send their requests.
 */

void
minislot_event(Simulation_Run_Ptr simulation_run, void * dummy_ptr)
{
  Simulation_Run_Data_Ptr data;
  Channel_Ptr channel;
  Link_Ptr link;
  long int k;
  int i;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);
  channel = data->reservation_channel;

  /* Minislot k starts now. */
  k = data->current_minislot + 1;

  /* End of minislot k - 1. */
  if(get_transmitting_stn_count(channel) > 0) {
    resolve_requests(simulation_run, k);
  }

  /* Start of minislot k. */
  data->current_minislot = k;

  for(i=0; i<NUMBER_OF_LINKS; i++) {
    link = data->links + i;

    if(link->mac_state != MAC_REQUESTING) continue;
    if(!minislot_allowed(data, link, k)) continue;

    /* ARQ no longer has a frame ready (for example, a late ACK
       cancelled a retransmission). The request is withdrawn. */
    if(!sender_has_eligible_frame(data, link)) {
      link->mac_state = MAC_IDLE;
      trace(simulation_run, "LINK %d MAC      no frame ready any more, "
	    "request withdrawn", link->id);
      continue;
    }

    /* Send the request (the Lab 3 channel state logic). */
    link->requesting = 1;
    increment_transmitting_stn_count(channel);

    if(get_channel_state(channel) != IDLE) {
      set_channel_state(channel, COLLISION);
    } else {
      set_channel_state(channel, SUCCESS);
    }

    trace(simulation_run, "LINK %d MAC      sends request in minislot %ld "
	  "(%.3f to %.3f ms)", link->id, k, minislot_start_time(data, k),
	  minislot_start_time(data, k + 1));
  }

  schedule_minislot_event(simulation_run, minislot_start_time(data, k + 1));
}

/*******************************************************************************/

long int
schedule_data_slot_event(Simulation_Run_Ptr simulation_run, Time event_time,
			 void * link)
{
  Event event;

  event.description = "Data Slot Start";
  event.function = data_slot_event;
  event.attachment = link;

  return simulation_run_schedule_event(simulation_run, event, event_time);
}

/*******************************************************************************/

/*
 * An assigned data slot starts. ARQ decides which frame is sent in it.
 * If ARQ has nothing to send the slot stays idle and the reservation
 * expires.
 */

void
data_slot_event(Simulation_Run_Ptr simulation_run, void * ptr)
{
  Link_Ptr link;
  Time now;

  link = (Link_Ptr) ptr;
  now = simulation_run_get_time(simulation_run);

  link->number_of_reservations++;
  link->accumulated_access_delay += now - link->need_time;

  trace(simulation_run, "LINK %d MAC      data slot starts (waited %.3f ms "
	"for channel access)", link->id, now - link->need_time);

  if(!sender_transmit_in_slot(simulation_run, link)) {
    link->number_of_unused_reservations++;
    link->mac_state = MAC_IDLE;
    trace(simulation_run, "LINK %d MAC      no frame ready, data slot is "
	  "left idle", link->id);
    mac_check_need(simulation_run, link);
  }
}
