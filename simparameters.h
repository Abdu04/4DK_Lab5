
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

#ifndef _SIMPARAMETERS_H_
#define _SIMPARAMETERS_H_

/*******************************************************************************/

/*
 * Link parameters, kept from Lab 4. All times in the simulation are in
 * milliseconds. Every data frame has the same length, so its
 * transmission time D is fixed.
 */

#define PACKET_LENGTH 1000          /* bits */
#define LINK_BIT_RATE 1e6           /* bits per second */
#define PACKET_XMT_TIME (1e3 * PACKET_LENGTH / LINK_BIT_RATE)   /* D = 1 ms */
#define PROPAGATION_DELAY 5.0       /* ms, in each direction */
#define ROUND_TRIP_DELAY (2 * PROPAGATION_DELAY)                /* = 10 ms */
#define TIMEOUT 15.0                /* ms, default retransmission timeout */

/* Two sender-receiver links share the forward data channel. */
#define NUMBER_OF_LINKS 2

/*
 * MAC parameters. The reservation channel is divided into minislots of
 * length D / M, where M is the number of minislots per frame
 * transmission time (X/Xr in Lab 3 Part 6). After a reservation
 * collision a sender waits a random number of minislots chosen
 * uniformly from [0, 2^Nc), with Nc capped at MAX_BACKOFF_EXPONENT
 * (the binary exponential backoff of Lab 3 Part 6).
 */

#define BASELINE_MINISLOTS 10       /* Lab 3 Part 6 default, X/Xr = 10 */
#define REDUCED_MINISLOTS 2         /* reduced to two per frame time */
#define MAX_BACKOFF_EXPONENT 10

/*
 * Run lengths. A backlogged run ends when RUNLENGTH distinct frames
 * have been delivered on the two links together (about 100000 per
 * link). A finite transfer is repeated REPLICATIONS times for each
 * random seed and the results are averaged.
 */

#define RUNLENGTH 200000
#define REPLICATIONS 200

/*
 * Comma separated list of random seeds to run. The same seeds are used for
 * every protocol and MAC case. STUDENT_ID is the student number of a
 * group member.
 */

#define STUDENT_ID 400435085
#define RANDOM_SEED_LIST STUDENT_ID, 333333, 222222, 44444

/*******************************************************************************/

/*
 * Experiment parameters. The experiments keep the part numbers of
 * Section 2 of Lab 4. GBN uses Wr = 1 and SR uses Wr = Ws.
 */

/* Part 1: short traces of a small finite transfer on both links. */
#define TRACE_NUMBER_OF_FRAMES 10   /* per link */
#define TRACE_WS 8
#define TRACE_ERROR_PROBABILITY 0.3

/* Part 2: backlogged links without errors, Ws = 1, ..., PART2_MAX_WS. */
#define PART2_MAX_WS 20

/* Part 5: timeout sweep (ms) with backlogged links. The round-trip
   propagation time is 10 ms. PART5_WS is the smallest send window that
   fills the error-free shared channel for every MAC case (Part 2), so
   a send window closes whenever a loss is being recovered and the MAC
   access delay enters the ARQ loss recovery. With a much larger window
   the two links always have a frame ready and the MAC cases differ
   very little. */
#define PART5_WS 6
#define PART5_PD 0.1
#define PART5_PA 0.1
#define PART5_TIMEOUT_LIST 2, 4, 6, 8, 9, 11, 12, 13, 15, 20, 25, 30, 40, 50, 75, 100

/* Part 6: finite transfer of PART6_NUMBER_OF_FRAMES frames on each link,
   for the send windows in PART6_WS_LIST. */
#define PART6_NUMBER_OF_FRAMES 100
#define PART6_ERROR_PROBABILITY 0.05
#define PART6_WS_LIST 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 14, 16, 20, 24, 28, 32, 40

/*******************************************************************************/

#endif /* simparameters.h */
