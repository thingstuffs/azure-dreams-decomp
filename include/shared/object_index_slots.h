#ifndef SHARED_OBJECT_INDEX_SLOTS_H
#define SHARED_OBJECT_INDEX_SLOTS_H

/* object_index_slots: a table of 8-byte slots indexed by an object's slot number. Town objects keep the
 * number at +0x60 or +0x40, the event-script commands of the Konami runtime take it as a byte operand, and
 * ms_mot_accpt_ow treats slot 1 specially. D_80082668/69/74/7C/80/88/B8 are fields of slots 1..11 declared
 * under their own addresses. The length is unknown (11 is the highest constant index).
 * object (+0x04): registered as (u8 *)object - 0x20, its 0x20-byte node header; ms_mot_accpt_ow returns
 * object + 0x20 after checking the header's type word at +0x10. unk_00 (+0x00) is only written (cleared when
 * an object is dropped). active (+0x01) is set when a motion request is accepted and cleared when its object
 * is ready. unk_02 (+0x02) is mostly read unsigned; the signed reads keep a cast. */
typedef struct ObjectIndexSlot {
    /* 0x00 */ signed char motion_id;
    /* 0x01 */ signed char active;
    /* 0x02 */ unsigned char motion_param;
    /* 0x03 */ unsigned char pad_03;
    /* 0x04 */ void *object;
} ObjectIndexSlot;

extern ObjectIndexSlot object_index_slots[];

#endif
