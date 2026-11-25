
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
 * ARQ sender of one link, adapted from Lab 4. The sender no longer
 * transmits as soon as its transmitter is free. ARQ only decides which
 * frame is eligible; the frame is sent when the MAC gives the link a
 * data slot (sender_transmit_in_slot).
 */

/*******************************************************************************/

#include <stdio.h>
#include "output.h"
#include "receiver.h"
#include "mac.h"
#include "sender.h"

/*******************************************************************************/

/*
 * Sender helper functions.
 */

static Sender_Slot_Ptr
get_sender_slot(Simulation_Run_Data_Ptr data, Link_Ptr link, long int seq)
{
  return link->send_window + (seq % data->parameters.ws);
}

/* The send window and the source allow a new frame. */

static int
new_frame_allowed(Simulation_Run_Data_Ptr data, Link_Ptr link)
{
  return (link->next_seq < link->send_base + data->parameters.ws &&
	  (data->parameters.number_of_frames == 0 ||
	   link->next_seq < data->parameters.number_of_frames));
}

/* Put one copy of frame seq of link onto the data channel. */

static void
start_transmission(Simulation_Run_Ptr simulation_run, Link_Ptr link,
		   long int seq)
{
  Simulation_Run_Data_Ptr data;
  Packet_Ptr new_packet;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  link->number_of_transmissions++;

  new_packet = (Packet_Ptr) xmalloc(sizeof(Packet));
  new_packet->link = link->id;
  new_packet->seq = seq;

  schedule_transmission_end_event(simulation_run,
				  mac_align_time(data,
				    simulation_run_get_time(simulation_run) +
				    PACKET_XMT_TIME),
				  (void *) new_packet);
}

/* A frame has been acknowledged. Stop its timer. A frame that was still
   waiting for channel access to be retransmitted is not resent. */

static void
acknowledge_frame(Simulation_Run_Ptr simulation_run, Sender_Slot_Ptr slot)
{
  if(!slot->acked && slot->retransmit) {
    trace(simulation_run, "LINK %d SENDER   frame %ld is ACKed while waiting "
	  "for channel access, its retransmission is cancelled", slot->link,
	  slot->seq);
  }

  slot->acked = 1;
  slot->retransmit = 0;

  if(slot->timer_id != 0) {
    simulation_run_deschedule_event(simulation_run, slot->timer_id);
    slot->timer_id = 0;
  }
}

/*******************************************************************************/

/*
 * A frame is eligible for transmission if it has timed out and is
 * waiting to be retransmitted, or if it is a new frame that the send
 * window and the source allow.
 */

int
sender_has_eligible_frame(Simulation_Run_Data_Ptr data, Link_Ptr link)
{
  long int seq;

  for(seq = link->send_base; seq < link->next_seq; seq++) {
    if(get_sender_slot(data, link, seq)->retransmit) return 1;
  }

  return new_frame_allowed(data, link);
}

/*
 * The link's data slot has started. Frames that have timed out are
 * retransmitted first, lowest sequence number first. Otherwise a new
 * frame is transmitted if the send window is not full and the source
 * has a frame available. Returns 0 if no frame is eligible.
 */

int
sender_transmit_in_slot(Simulation_Run_Ptr simulation_run, Link_Ptr link)
{
  Simulation_Run_Data_Ptr data;
  Sender_Slot_Ptr slot;
  long int seq;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  /* Look for a frame that needs to be retransmitted. */
  for(seq = link->send_base; seq < link->next_seq; seq++) {
    slot = get_sender_slot(data, link, seq);

    if(slot->retransmit) {
      slot->retransmit = 0;
      trace(simulation_run, "LINK %d SENDER   retransmits frame %ld",
	    link->id, seq);
      start_transmission(simulation_run, link, seq);
      return 1;
    }
  }

  /* Otherwise send a new frame if the window and the source allow it. */
  if(new_frame_allowed(data, link)) {

    seq = link->next_seq++;

    slot = get_sender_slot(data, link, seq);
    slot->link = link->id;
    slot->seq = seq;
    slot->acked = 0;
    slot->retransmit = 0;
    slot->timer_id = 0;

    trace(simulation_run, "LINK %d SENDER   transmits new frame %ld "
	  "(send window %ld to %ld)", link->id, seq, link->send_base,
	  link->send_base + data->parameters.ws - 1);
    start_transmission(simulation_run, link, seq);
    return 1;
  }

  return 0;
}

/*******************************************************************************/

long int
schedule_transmission_end_event(Simulation_Run_Ptr simulation_run,
				Time event_time,
				void * packet)
{
  Event event;

  event.description = "End of Frame";
  event.function = transmission_end_event;
  event.attachment = packet;

  return simulation_run_schedule_event(simulation_run, event, event_time);
}

/*******************************************************************************/

/*
 * The last bit of a data frame has left the sender, so the link's data
 * slot is over. The frame reaches the receiver one propagation delay
 * later. The retransmission timer of the frame is started now, so it
 * never runs while the frame waits for channel access. The sender may
 * now reserve a data slot for its next eligible frame.
 */

void
transmission_end_event(Simulation_Run_Ptr simulation_run, void * packet)
{
  Packet_Ptr this_packet;
  Link_Ptr link;
  Sender_Slot_Ptr slot;
  Time now;
  Simulation_Run_Data_Ptr data;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);
  now = simulation_run_get_time(simulation_run);

  this_packet = (Packet_Ptr) packet;
  link = data->links + this_packet->link;

  /* Start the timer, unless the frame was ACKed, or was marked to be
     sent again, while this copy was being transmitted. */
  slot = get_sender_slot(data, link, this_packet->seq);

  if(this_packet->seq >= link->send_base && !slot->acked &&
     !slot->retransmit) {
    slot->timer_id = schedule_timeout_event(simulation_run,
					    mac_align_time(data, now +
					      data->parameters.timeout),
					    (void *) slot);
    trace(simulation_run, "LINK %d SENDER   end of frame %ld, timer runs "
	  "to %.3f ms", link->id, this_packet->seq,
	  now + data->parameters.timeout);
  }

  /* The frame propagates to the receiver. */
  schedule_data_arrival_event(simulation_run,
			      mac_align_time(data, now + PROPAGATION_DELAY),
			      (void *) this_packet);

  /* The data slot is over and the reservation has been used. */
  link->mac_state = MAC_IDLE;
  mac_check_need(simulation_run, link);
}

/*******************************************************************************/

long int
schedule_timeout_event(Simulation_Run_Ptr simulation_run,
		       Time event_time,
		       void * slot)
{
  Event event;

  event.description = "Timeout";
  event.function = timeout_event;
  event.attachment = slot;

  return simulation_run_schedule_event(simulation_run, event, event_time);
}

/*******************************************************************************/

/*
 * The timer of an unacknowledged frame has expired. Mark the frame for
 * retransmission. It is sent in the next data slot that the link gets,
 * ahead of any new frame.
 *
 * The receiver only accepts frames inside its window of Wr frames.
 * While frame seq is missing at the receiver, frames seq + Wr and
 * beyond are outside the receive window and are discarded. These
 * outstanding frames are therefore marked for retransmission as well
 * and are resent in order after frame seq. With Wr = 1 this is GBN.
 * With Wr = Ws only the timed out frame is resent (pure SR).
 */

void
timeout_event(Simulation_Run_Ptr simulation_run, void * ptr)
{
  Sender_Slot_Ptr slot, other_slot;
  Link_Ptr link;
  long int seq, go_back_count = 0;
  Simulation_Run_Data_Ptr data;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  slot = (Sender_Slot_Ptr) ptr;
  link = data->links + slot->link;

  slot->timer_id = 0;
  slot->retransmit = 1;

  for(seq = slot->seq + data->parameters.wr; seq < link->next_seq; seq++) {
    other_slot = get_sender_slot(data, link, seq);

    if(!other_slot->acked && !other_slot->retransmit) {
      other_slot->retransmit = 1;
      go_back_count++;

      if(other_slot->timer_id != 0) {
	simulation_run_deschedule_event(simulation_run, other_slot->timer_id);
	other_slot->timer_id = 0;
      }
    }
  }

  trace(simulation_run, "LINK %d SENDER   timeout of frame %ld (%ld "
	"outstanding frames beyond the receive window will also be resent)",
	link->id, slot->seq, go_back_count);

  /* The retransmission needs channel access like any other frame. If
     the link is already waiting for access, or holds a data slot that
     has not started, that slot carries the retransmission ahead of any
     new frame. */
  if(link->mac_state == MAC_REQUESTING) {
    trace(simulation_run, "LINK %d SENDER   (link is already waiting for "
	  "channel access: its next data slot carries the retransmission)",
	  link->id);
  } else if(link->mac_state == MAC_RESERVED &&
	    link->slot_start > simulation_run_get_time(simulation_run)) {
    trace(simulation_run, "LINK %d SENDER   (the data slot reserved at %.3f "
	  "ms carries the retransmission)", link->id, link->slot_start);
  }

  mac_check_need(simulation_run, link);
}

/*******************************************************************************/

long int
schedule_ack_arrival_event(Simulation_Run_Ptr simulation_run,
			   Time event_time,
			   void * ack)
{
  Event event;

  event.description = "ACK Arrival";
  event.function = ack_arrival_event;
  event.attachment = ack;

  return simulation_run_schedule_event(simulation_run, event, event_time);
}

/*******************************************************************************/

/*
 * An error free ACK has arrived at the sender of a link. Mark the
 * frames that it acknowledges and slide the send window. A frame that
 * was waiting for channel access to be retransmitted is no longer
 * resent if this ACK covers it.
 */

void
ack_arrival_event(Simulation_Run_Ptr simulation_run, void * ptr)
{
  Ack_Ptr this_ack;
  Link_Ptr link;
  long int seq;
  Simulation_Run_Data_Ptr data;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  this_ack = (Ack_Ptr) ptr;
  link = data->links + this_ack->link;

  /* Cumulative part: all frames below rn have been received. */
  for(seq = link->send_base; seq < this_ack->rn && seq < link->next_seq;
      seq++) {
    acknowledge_frame(simulation_run, get_sender_slot(data, link, seq));
  }

  /* Selective part: frame seq has been received. */
  if(this_ack->seq >= link->send_base && this_ack->seq < link->next_seq) {
    acknowledge_frame(simulation_run,
		      get_sender_slot(data, link, this_ack->seq));
  }

  /* Slide the send window past the acknowledged frames. */
  while(link->send_base < link->next_seq &&
	get_sender_slot(data, link, link->send_base)->acked) {
    link->send_base++;
  }

  trace(simulation_run, "LINK %d SENDER   receives ACK (RN=%ld, seq=%ld), "
	"send window now %ld to %ld", link->id, this_ack->rn, this_ack->seq,
	link->send_base, link->send_base + data->parameters.ws - 1);

  xfree((void *) this_ack);

  /* A finite transfer is complete when every frame has been ACKed. */
  if(data->parameters.number_of_frames > 0 &&
     link->send_base == data->parameters.number_of_frames &&
     link->completion_time < 0) {
    link->completion_time = simulation_run_get_time(simulation_run);
    data->number_of_links_completed++;
    trace(simulation_run, "LINK %d SENDER   transfer complete", link->id);
  }

  mac_check_need(simulation_run, link);
}
