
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
#include <stdarg.h>
#include "simparameters.h"
#include "main.h"
#include "output.h"

/*******************************************************************************/

/*
 * Write one line of the event trace, stamped with the current time.
 * Nothing is written unless the run has a trace file.
 */

void
trace(Simulation_Run_Ptr simulation_run, const char * format, ...)
{
  va_list arguments;
  Simulation_Run_Data_Ptr data;

  data = (Simulation_Run_Data_Ptr) simulation_run_data(simulation_run);

  if(data->trace_file == NULL) return;

  fprintf(data->trace_file, "%8.3f ms  ",
	  simulation_run_get_time(simulation_run));

  va_start(arguments, format);
  vfprintf(data->trace_file, format, arguments);
  va_end(arguments);

  fprintf(data->trace_file, "\n");
}

/*******************************************************************************/

/*
 * The results are written as one CSV line per curve, MAC case, data
 * point and random seed.
 */

void
output_header(FILE * file)
{
  fprintf(file, "curve,mac,ws,wr,pd,pa,timeout,number_of_frames,seed,"
	  "throughput_link0,throughput_link1,efficiency,attempts_per_frame,"
	  "access_delay,collisions_per_reservation,unused_reservations,"
	  "completion_time_link0,completion_time_link1,"
	  "completion_time_mean,end_time\n");
}

void
output_results(FILE * file, const char * curve, Mac_Parameters mac,
	       Arq_Parameters parameters, unsigned random_seed,
	       Sim_Results results)
{
  fprintf(file, "%s,%s,%d,%d,%g,%g,%g,%ld,%u,%.6f,%.6f,%.6f,%.6f,"
	  "%.6f,%.6f,%.6f,%.4f,%.4f,%.4f,%.4f\n",
	  curve, mac.name, parameters.ws, parameters.wr, parameters.pd,
	  parameters.pa, parameters.timeout, parameters.number_of_frames,
	  random_seed, results.throughput[0], results.throughput[1],
	  results.efficiency, results.attempts_per_frame,
	  results.access_delay, results.collisions_per_reservation,
	  results.unused_reservations, results.completion_time[0],
	  results.completion_time[1],
	  (results.completion_time[0] + results.completion_time[1]) / 2,
	  results.end_time);
}
