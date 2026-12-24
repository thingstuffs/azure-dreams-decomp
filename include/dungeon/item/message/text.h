#ifndef DUNGEON_ITEM_MESSAGE_TEXT_H
#define DUNGEON_ITEM_MESSAGE_TEXT_H

#include "common.h"
#include "shared/dungeon_item_entries.h"

u8 *expand_text_control_codes(const u8 *source, u8 *buffer);
u8 *copy_selected_text_without_terminator(DungeonItemEntry *item, u8 *dest);

/* 0xA starts a new line. 8 and 0x11 are written as well; what they do is not known. */
u8 *write_text_byte_and_advance(s8 value, u8 *dest);

void *copy_four_text_bytes(u8 *source, u8 *buffer);

struct ActorRecord;

u8 *append_entity_display_text(struct ActorRecord *record, u8 *out);
u8 *append_item_name_with_value(DungeonItemEntry *item, u8 *buffer);
u8 *clear_byte_and_advance(u8 *byte_ptr);

extern u8 dungeon_trap_stepped_on_lead_message[];
extern u8 dungeon_trap_stepped_on_mid_text[];
extern u8 dungeon_trap_stepped_on_tail_message[];
extern u8 malicious_light_after_item_name_text[];
extern u8 malicious_light_follow_up_message[];
extern u8 malicious_light_period[];

#endif
