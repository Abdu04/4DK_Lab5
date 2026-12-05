
/*
 * Cross Layer Network Protocol Design and Simulation 
 * 
 * COE 4DK4 Lab 5
 * 
 */

/*******************************************************************************/

#ifndef _OUTPUT_H_
#define _OUTPUT_H_

/*******************************************************************************/

#include "main.h"

/*******************************************************************************/

/*
 * Function prototypes
 */

void
trace(Simulation_Run_Ptr, const char *, ...);

void
output_header(FILE *);

void
output_results(FILE *, const char *, Mac_Parameters, Arq_Parameters,
	       unsigned, Sim_Results);

/*******************************************************************************/

#endif /* output.h */
