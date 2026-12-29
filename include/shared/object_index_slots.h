#ifndef SHARED_OBJECT_INDEX_SLOTS_H
#define SHARED_OBJECT_INDEX_SLOTS_H

struct ObjectNodeHeader;

/* object_index_slots: 8-byte slots indexed by the slot number of an object; initialize_message_window_runtime_task
 * clears 107 of them. Town objects keep the number in their record, event-script commands take it as a byte operand,
 * and ms_mot_accpt_ow treats slot 1 specially. motion_id picks the handler of the object: for persons 2 to 21 a common
 * one and from 22 on one of the person's own, for the player one of a single table; a negative value cancels. active is
 * set when a motion request is accepted and cleared when the object is ready. motion_param is a signed argument of the
 * motion; -128 as the speed of a move puts the object at its target at once. node is the node header of the
 * registered object. */
typedef struct ObjectIndexSlot {
    /* 0x00 */ signed char motion_id;
    /* 0x01 */ signed char active;
    /* 0x02 */ signed char motion_param;
    /* 0x03 */ unsigned char pad_03;
    /* 0x04 */ struct ObjectNodeHeader *node;
} ObjectIndexSlot;

extern ObjectIndexSlot object_index_slots[];

#endif
