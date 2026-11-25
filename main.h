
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

/**********************************************************************/

#ifndef _MAIN_H_
#define _MAIN_H_

/**********************************************************************/

#include <stdio.h>
#include "simlib.h"
#include "simparameters.h"
#include "channel.h"

/**********************************************************************/

typedef double Time;

/**********************************************************************/

/*
 * ARQ parameters of one simulation run, used by both links. The
 * general SR ARQ protocol of Lab 4 is simulated. Wr = 1 gives GBN and
 * Ws = Wr = 1 gives S&W.
 */

typedef struct _arq_parameters_
{
  int ws;                 /* send window size */
  int wr;                 /* receive window size */
  double pd;              /* data frame error probability */
  double pa;              /* ACK error probability */
  Time timeout;           /* retransmission timeout (ms) */
  long int number_of_frames; /* per link, 0 = continuously backlogged */
} Arq_Parameters, * Arq_Parameters_Ptr;

/*
 * MAC parameters. SCHEDULED is the collision-free baseline: the
 * even-numbered minislots belong to link 0 and the odd-numbered
 * minislots to link 1. CONTENTION is slotted ALOHA: either link may
 * send a request in any minislot.
 */

typedef enum {SCHEDULED, CONTENTION} Mac_Mode;

typedef struct _mac_parameters_
{
  char name[32];          /* label used in the results files */
  Mac_Mode mode;
  int minislots_per_frame; /* M, minislot length = D / M */
} Mac_Parameters, * Mac_Parameters_Ptr;

/* Results of one simulation run. */

typedef struct _sim_results_
{
  double throughput[NUMBER_OF_LINKS]; /* distinct frames delivered * D / T */
  double efficiency;          /* shared channel: sum of the throughputs */
  double attempts_per_frame;  /* data transmissions / delivered frames */
  Time access_delay;          /* mean MAC access delay per reservation */
  double collisions_per_reservation;
  double unused_reservations; /* fraction of reserved data slots unused */
  Time completion_time[NUMBER_OF_LINKS]; /* finite transfers only (ms) */
  Time end_time;              /* T, clock time at the end of the run */
} Sim_Results, * Sim_Results_Ptr;

/**********************************************************************/

/* One copy of a data frame travelling on the forward data channel. */

typedef struct _packet_
{
  int link;
  long int seq;
} Packet, * Packet_Ptr;

/*
 * An ACK travelling on the dedicated reverse channel of a link. rn is
 * the next in-order frame that the receiver expects, i.e., all frames
 * below rn are acknowledged (cumulative). seq is the frame that the
 * receiver has just accepted, or -1 if the data frame was outside the
 * receive window and was discarded (selective).
 */

typedef struct _ack_
{
  int link;
  long int rn;
  long int seq;
} Ack, * Ack_Ptr;

/* The state of one frame in the send window of a link. */

typedef struct _sender_slot_
{
  int link;
  long int seq;
  int acked;              /* an ACK has been received for this frame */
  int retransmit;         /* timed out, waiting for channel access */
  long int timer_id;      /* timeout event id, 0 if timer not running */
} Sender_Slot, * Sender_Slot_Ptr;

/*
 * MAC state of a sender. MAC_IDLE: no reservation is held or needed.
 * MAC_REQUESTING: the sender has an eligible frame and is trying to
 * win a minislot. MAC_RESERVED: the sender has been assigned a data
 * slot and has not finished using it. A sender holds at most one
 * reservation at a time.
 */

typedef enum {MAC_IDLE, MAC_REQUESTING, MAC_RESERVED} Mac_State;

/* One sender-receiver link. */

typedef struct _link_
{
  int id;

  /* ARQ sender. Outstanding frames are send_base ... next_seq-1. */
  long int send_base;
  long int next_seq;
  Sender_Slot_Ptr send_window;  /* ws slots, frame seq is in seq % ws */

  /* ARQ receiver. The receive window is rcv_base ... rcv_base+wr-1. */
  long int rcv_base;
  int * rcv_window;             /* wr flags, frame seq is in seq % wr */

  /* MAC sender. */
  Mac_State mac_state;
  long int next_attempt;        /* first minislot of the next request */
  int collision_count;          /* collisions of the current request */
  int requesting;               /* sent a request in the current minislot */
  Time need_time;               /* when the wait for channel access began */
  Time slot_start;              /* start of the assigned data slot */

  /* Statistics. */
  long int number_of_transmissions;
  long int number_of_frames_delivered;
  long int number_of_reservations;
  long int number_of_unused_reservations;
  long int number_of_collisions;
  Time accumulated_access_delay;
  Time completion_time;         /* < 0 until a finite transfer is done */
} Link, * Link_Ptr;

/**********************************************************************/

typedef struct _simulation_run_data_
{
  Arq_Parameters parameters;
  Mac_Parameters mac;
  Time minislot_duration;       /* D / M */

  Link links[NUMBER_OF_LINKS];

  /* Reservation channel (Lab 3 channel model) and the minislot that
     started most recently. */
  Channel_Ptr reservation_channel;
  long int current_minislot;

  /* Forward data channel: end of the last data slot assigned. */
  Time data_channel_free_time;

  /* Statistics. */
  long int number_of_frames_delivered;  /* both links */
  int number_of_links_completed;

  FILE * trace_file;            /* NULL = no event trace */
} Simulation_Run_Data, * Simulation_Run_Data_Ptr;

/**********************************************************************/

/*
 * Function prototypes
 */

Sim_Results
simulation_run_arq_mac(Arq_Parameters, Mac_Parameters, FILE *);

int
main(int, char * []);

/**********************************************************************/

#endif /* main.h */
