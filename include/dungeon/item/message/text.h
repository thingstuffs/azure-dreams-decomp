#ifndef DUNGEON_ITEM_MESSAGE_TEXT_H
#define DUNGEON_ITEM_MESSAGE_TEXT_H

#include "common.h"
#include "engine/script/opcodes.h"
#include "shared/dungeon_item_entries.h"

u8 *expand_text_control_codes(const u8 *src, u8 *dst);
u8 *copy_selected_text_without_terminator(DungeonItemEntry *item, u8 *dest);

/* Messages run as scripts: a byte from 0x01 to 0x7F where a command starts is an opcode (enum ScriptOpcode, up to
 * 0x58); zero returns to the text that called this one. */
u8 *write_text_byte_and_advance(s8 value, u8 *dest);

/* Copies an address, the operand of SCRIPT_OP_CALL_NATIVE. */
void *append_native_call_address(u8 *src, u8 *dst);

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
