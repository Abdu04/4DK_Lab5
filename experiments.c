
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

#include <stdio.h>
#include <stdlib.h>
#include "simparameters.h"
#include "main.h"
#include "output.h"
#include "experiments.h"

/*******************************************************************************/

#define ARRAY_SIZE(a) ((int) (sizeof(a) / sizeof((a)[0])))

/*
 * The three MAC cases simulated for every data point:
 *
 *   Sched M=10  collision-free baseline, odd/even minislots, Lab 3's
 *               10 minislots per frame time
 *   Sched M=2   collision-free, odd/even minislots, 2 minislots per
 *               frame time (each sender gets one minislot per cycle)
 *   ALOHA M=2   slotted ALOHA contention in either of the 2 minislots
 *
 * Sched M=10 against Sched M=2 isolates the effect of fewer
 * reservation opportunities per cycle. Sched M=2 against ALOHA M=2
 * isolates the effect of contention.
 */

#define NUMBER_OF_MAC_CASES 3

static Mac_Parameters
get_mac_case(int i)
{
  Mac_Parameters mac;

  switch(i) {
  case 0:
    mac.mode = SCHEDULED;
    mac.minislots_per_frame = BASELINE_MINISLOTS;
    break;
  case 1:
    mac.mode = SCHEDULED;
    mac.minislots_per_frame = REDUCED_MINISLOTS;
    break;
  default:
    mac.mode = CONTENTION;
    mac.minislots_per_frame = REDUCED_MINISLOTS;
    break;
  }

  sprintf(mac.name, "%s M=%d", (mac.mode == SCHEDULED) ? "Sched" : "ALOHA",
	  mac.minislots_per_frame);
  return mac;
}

static FILE *
open_results_file(const char * name)
{
  FILE * file;

  if((file = fopen(name, "w")) == NULL) {
    printf("Error: cannot open %s (run from the directory that contains "
	   "the results directory)\n", name);
    exit(1);
  }
  printf("Writing %s\n", name);
  fflush(stdout);
  return file;
}

/*******************************************************************************/

/*
 * Simulate one data point of one curve. A new simulation run is done
 * for each random number generator seed defined in simparameters.h. For
 * a finite transfer, REPLICATIONS transfers are done for each seed and
 * their results are averaged.
 */

static void
run_data_point(FILE * file, const char * curve, Mac_Parameters mac, int ws,
	       int wr, double pd, double pa, Time timeout,
	       long int number_of_frames)
{
  unsigned random_seed;
  unsigned RANDOM_SEEDS[] = {RANDOM_SEED_LIST, 0};
  Arq_Parameters parameters;
  Sim_Results results, mean;
  int i, k, j = 0, replications;

  parameters.ws = ws;
  parameters.wr = wr;
  parameters.pd = pd;
  parameters.pa = pa;
  parameters.timeout = timeout;
  parameters.number_of_frames = number_of_frames;

  replications = (number_of_frames > 0) ? REPLICATIONS : 1;

  while ((random_seed = RANDOM_SEEDS[j++]) != 0) {

    /* Set the random generator seed. */
    random_generator_initialize(random_seed);

    mean.efficiency = 0.0;
    mean.attempts_per_frame = 0.0;
    mean.access_delay = 0.0;
    mean.collisions_per_reservation = 0.0;
    mean.unused_reservations = 0.0;
    mean.end_time = 0.0;
    for(k=0; k<NUMBER_OF_LINKS; k++) {
      mean.throughput[k] = 0.0;
      mean.completion_time[k] = 0.0;
    }

    for(i=0; i<replications; i++) {
      results = simulation_run_arq_mac(parameters, mac, NULL);

      mean.efficiency += results.efficiency / replications;
      mean.attempts_per_frame += results.attempts_per_frame / replications;
      mean.access_delay += results.access_delay / replications;
      mean.collisions_per_reservation +=
	results.collisions_per_reservation / replications;
      mean.unused_reservations += results.unused_reservations / replications;
      mean.end_time += results.end_time / replications;
      for(k=0; k<NUMBER_OF_LINKS; k++) {
	mean.throughput[k] += results.throughput[k] / replications;
	mean.completion_time[k] += results.completion_time[k] / replications;
      }
    }

    output_results(file, curve, mac, parameters, random_seed, mean);
  }
}

/*
 * Simulate one data point for GBN (Wr = 1) and SR (Wr = Ws) with the
 * same MAC case. With Ws = 1 both are S&W.
 */

static void
run_gbn_and_sr(FILE * file, Mac_Parameters mac, int ws, double pd,
	       double pa, Time timeout, long int number_of_frames)
{
  run_data_point(file, "GBN", mac, ws, 1, pd, pa, timeout, number_of_frames);
  run_data_point(file, "SR", mac, ws, ws, pd, pa, timeout, number_of_frames);
}

/*******************************************************************************/

/*
 * Part 1: Simulation verification. Short event traces of a small finite
 * transfer on both links for GBN and SR with each MAC case, first
 * without errors and then with pd = pa = TRACE_ERROR_PROBABILITY.
 */

static void
run_trace(FILE * file, const char * protocol, Mac_Parameters mac, int ws,
	  int wr, double p)
{
  unsigned RANDOM_SEEDS[] = {RANDOM_SEED_LIST, 0};
  Arq_Parameters parameters;
  Sim_Results results;

  parameters.ws = ws;
  parameters.wr = wr;
  parameters.pd = p;
  parameters.pa = p;
  parameters.timeout = TIMEOUT;
  parameters.number_of_frames = TRACE_NUMBER_OF_FRAMES;

  fprintf(file, "%s, %s: Ws = %d, Wr = %d, pd = %g, pa = %g, timeout = %g "
	  "ms, %d frames per link, minislot = %g ms, seed = %u\n\n",
	  protocol, mac.name, ws, wr, p, p, TIMEOUT, TRACE_NUMBER_OF_FRAMES,
	  PACKET_XMT_TIME / mac.minislots_per_frame, RANDOM_SEEDS[0]);

  random_generator_initialize(RANDOM_SEEDS[0]);
  results = simulation_run_arq_mac(parameters, mac, file);

  fprintf(file, "\nCompletion time: link 0 = %.3f ms, link 1 = %.3f ms. "
	  "T = %.3f ms\n", results.completion_time[0],
	  results.completion_time[1], results.end_time);
  fprintf(file, "Normalized throughput: link 0 = %.4f, link 1 = %.4f, "
	  "shared-channel efficiency = %.4f\n", results.throughput[0],
	  results.throughput[1], results.efficiency);
  fprintf(file, "Transmission attempts per frame = %.3f, mean MAC access "
	  "delay = %.3f ms, collisions per reservation = %.3f\n\n\n",
	  results.attempts_per_frame, results.access_delay,
	  results.collisions_per_reservation);
}

void
experiment_part1(void)
{
  double P[] = {0.0, TRACE_ERROR_PROBABILITY};
  FILE * file;
  int i, m;

  file = open_results_file("results/part1_trace.txt");

  for(m=0; m<NUMBER_OF_MAC_CASES; m++) {
    for(i=0; i<ARRAY_SIZE(P); i++) {
      run_trace(file, "GBN", get_mac_case(m), TRACE_WS, 1, P[i]);
      run_trace(file, "SR", get_mac_case(m), TRACE_WS, TRACE_WS, P[i]);
    }
  }

  fclose(file);
}

/*******************************************************************************/

/*
 * Part 2: Backlogged links without errors. Throughput of each link and
 * shared-channel efficiency versus Ws. Question: how large must each
 * send window be to fill the shared channel once the MAC access delay
 * is added to the round trip, and how does it depend on the MAC case?
 */

void
experiment_part2(void)
{
  FILE * file;
  int m, ws;

  file = open_results_file("results/part2.csv");
  output_header(file);

  for(m=0; m<NUMBER_OF_MAC_CASES; m++) {
    for(ws=1; ws<=PART2_MAX_WS; ws++) {
      run_gbn_and_sr(file, get_mac_case(m), ws, 0.0, 0.0, TIMEOUT, 0);
    }
  }

  fclose(file);
}

/*******************************************************************************/

/*
 * Part 5: Effect of the retransmission timeout. Throughput of each
 * link, shared-channel efficiency and attempts per frame versus the
 * timeout with pd, pa and Ws fixed. Question: how do MAC contention and
 * fewer reservation opportunities affect the choice of the timeout?
 */

void
experiment_part5(void)
{
  double TIMEOUTS[] = {PART5_TIMEOUT_LIST};
  FILE * file;
  int i, m;

  file = open_results_file("results/part5.csv");
  output_header(file);

  for(m=0; m<NUMBER_OF_MAC_CASES; m++) {
    for(i=0; i<ARRAY_SIZE(TIMEOUTS); i++) {
      run_gbn_and_sr(file, get_mac_case(m), PART5_WS, PART5_PD, PART5_PA,
		     TIMEOUTS[i], 0);
    }
  }

  fclose(file);
}

/*******************************************************************************/

/*
 * Part 6: Finite transfer of number_of_frames frames on each link. Mean
 * transfer completion time versus Ws. Question: how do the initial
 * channel access, the MAC access delay and errors change the completion
 * time and the best send window? The completion time of a link runs
 * from t = 0, when both senders start reserving (so the initial channel
 * access waiting is included), to the ACK that acknowledges its last
 * frame.
 */

static void
run_finite_transfer(const char * name, long int number_of_frames,
		    double pd, double pa)
{
  int WS[] = {PART6_WS_LIST};
  FILE * file;
  int i, m;

  file = open_results_file(name);
  output_header(file);

  for(m=0; m<NUMBER_OF_MAC_CASES; m++) {
    for(i=0; i<ARRAY_SIZE(WS); i++) {
      run_gbn_and_sr(file, get_mac_case(m), WS[i], pd, pa, TIMEOUT,
		     number_of_frames);
    }
  }

  fclose(file);
}

void
experiment_part6(void)
{
  double p = PART6_ERROR_PROBABILITY;
  long int n = PART6_NUMBER_OF_FRAMES;

  run_finite_transfer("results/part6_case1.csv", n, 0.0, 0.0);
  run_finite_transfer("results/part6_case2.csv", n, p, 0.0);
  run_finite_transfer("results/part6_case3.csv", n, p, p);
}
