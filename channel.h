
/*
 * Cross Layer Network Protocol Design and Simulation 
 * 
 * COE 4DK4 Lab 5
 * 
 */

/**********************************************************************/

#ifndef _CHANNEL_H_
#define _CHANNEL_H_

/**********************************************************************/

#include "simlib.h"
#include "simparameters.h"

/**********************************************************************/

typedef enum {IDLE, SUCCESS, COLLISION} Channel_State;

typedef struct _channel_
{
  Channel_State state;
  int transmitting_stn_count;
} Channel, * Channel_Ptr;

/**********************************************************************/

/*
 * Function prototypes
 */

Channel_Ptr
channel_new(void);

Channel_State
get_channel_state(Channel_Ptr);

void
set_channel_state(Channel_Ptr, Channel_State);

int
get_transmitting_stn_count(Channel_Ptr);

void
increment_transmitting_stn_count(Channel_Ptr);

void
decrement_transmitting_stn_count(Channel_Ptr);

void
reset_transmitting_stn_count(Channel_Ptr);

/**********************************************************************/

#endif /* channel.h */






