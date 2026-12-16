#ifndef SHARED_ACTOR_STATUS_H
#define SHARED_ACTOR_STATUS_H

/* Four actor status id/value pairs occupy +0x2C..+0x33. The status query,
 * clear, find and replay routines agree on two signed bytes per slot.
 * Keep the two-byte stride and one-byte alignment, including local copies
 * made by replay_actor_status_slots. This is not an ObjectIndexSlot. */
typedef struct ActorStatusSlot {
    signed char type;
    signed char value;
} ActorStatusSlot;

#endif
