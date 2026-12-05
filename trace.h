
/*
 * Cross Layer Network Protocol Design and Simulation 
 * 
 * COE 4DK4 Lab 5
 * 
 */

/**********************************************************************/

#ifndef _TRACE_H_
#define _TRACE_H_

/**********************************************************************/

#define DO(x) x
#define IGNORE(x)

/* Uncomment the next statement to activate trace. */
/* #define TRACE_ON */

#ifdef TRACE_ON
#define TRACE DO
#else
#define TRACE IGNORE
#endif

#define TRACEF(a) { printf("%s @ line %u\n", __FILE__, __LINE__); \
    a;								  \
    fflush(stdout); }

/**********************************************************************/

#endif /* trace.h */


