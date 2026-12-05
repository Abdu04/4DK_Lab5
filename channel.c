
/*
 * Cross Layer Network Protocol Design and Simulation 
 * 
 * COE 4DK4 Lab 5
 * 
 */

/*******************************************************************************/

#include <stdio.h>
#include "simparameters.h"
#include "main.h"
#include "channel.h"

/*******************************************************************************/

/*
 * Define some channel state helper functions.
 */

Channel_Ptr
channel_new() 
{
  Channel_Ptr new_channel;

  new_channel = (Channel_Ptr) xmalloc(sizeof(Channel));
  set_channel_state(new_channel, IDLE);
  reset_transmitting_stn_count(new_channel);
  return new_channel;
}

Channel_State
get_channel_state(Channel_Ptr channel)
{
  return channel->state;
}

void
set_channel_state(Channel_Ptr channel, Channel_State state)
{
  channel->state = state;
}

int
get_transmitting_stn_count(Channel_Ptr channel)
{
  return channel->transmitting_stn_count;
}

void
increment_transmitting_stn_count(Channel_Ptr channel)
{
  channel->transmitting_stn_count++;
}

void
decrement_transmitting_stn_count(Channel_Ptr channel)
{
  channel->transmitting_stn_count--;
}

void
reset_transmitting_stn_count(Channel_Ptr channel)
{
  channel->transmitting_stn_count = 0;
}

