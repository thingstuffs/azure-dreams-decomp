/* Place floor traps, run their effects and restart animated traps when the effect finishes. */
/* Place floor traps, run their effects and restart animated traps when the effect finishes. */
#include "shared/dungeon_item_entries.h"
#include "engine/graphics/sprite_animation.h"
#include "shared/item_ids.h"
#include "dungeon/level/tile_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/level/floor_trap_placement_and_effects.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/level/tile.h"

/* Selects and initializes an entry at the given position, returning its slot. */
s32 place_floor_trap_at_tile(s16 x, s16 y, s16 z, s32 type_id, ObjectNodeHeader *attached_node) {
    s16 slot;
    s32 placement_slot;
    s16 entry_type;
    DungeonItemEntry *entries;
    DungeonItemEntry *entry;
    FloorObjectSpriteSource source;

    entry_type = type_id;
    slot = find_floor_object_at_tile_and_height(x, y, z);
    if (slot < 0) {
        placement_slot = find_first_free_floor_object_slot();
        if ((s16)placement_slot < 0) {
            placement_slot = 0x1F;
        }
        slot = placement_slot;
    }
    clear_slot_and_detach_entity(slot);
    entries = floor_objects;
    entry = &entries[slot];
    entry->kind = ITEM_KIND_TRAP;
    entry->flags = TRAP_HIDDEN | TRAP_STAYS_HIDDEN;
    entry->subtype = entry_type;
    entry->amount = 0;
    dungeon_floor_object_positions[slot].x = x;
    dungeon_floor_object_positions[slot].y = y;
    set_tile_flags_or_count_occupant(x, y, TILE_HAS_OBJECT);
    dungeon_floor_object_positions[slot].height = z;
    dungeon_floor_object_positions[slot].flags = 0;
    dungeon_floor_object_positions[slot].attached_node = attached_node;
    /* Both callers clear this again. */
    source = floor_object_sprite_sources[entry_type];
    dungeon_floor_object_positions[slot].sprite_source = source.part;
    return slot;
}

/* Process the target with parameters 7 and 16 and report success. */
s32 apply_speed_status_to_target(ActorRecord *target) {
    set_or_clear_actor_status_slot(target, STATUS_SPEED, 16);
    return 1;
}

/* Handle a nonzero type 2 query result and always return success. */
s32 clear_confusion_status(ActorRecord *actor) {
    if (get_entity_effect_value(&actor->creature, STATUS_CONFUSION) != 0) {
        end_actor_status_effects(actor, STATUS_CONFUSION);
        display_message_after_actor_name(actor, confusion_cleared_text);
    }
    return 1;
}

/* Run the selected trap handler and return its result. On success, advance turns if trap_ignores_luck is set and
 * restart the trap sprite only for animated slots. */
s32 run_floor_trap_effect(s32 handler_id, ActorRecord *actor, s32 slot_id, s8 ignores_luck) {
    s32 trap_result;
    DungeonFloorObjectPosition *trap_position;
    DungeonFloorObjectPosition *slot_base;
    s16 slot_index = slot_id;

    trap_ignores_luck = ignores_luck;
    trap_result = floor_trap_effect_handlers[(s16)handler_id](actor, slot_index, slot_id << 16);
    if (trap_result != TRAP_RESULT_PENDING) {
        if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        }
        slot_base = dungeon_floor_object_positions;
        trap_position = &slot_base[slot_index];
        if (trap_position->flags & FLOOR_OBJECT_ANIMATED) {
            s32 trap_type = floor_objects[slot_index].subtype;

            select_sprite_source_entry(trap_position, floor_object_sprite_sources[trap_type].list, 0);
            trap_position->flags &= (0xFFFF & ~SPRITE_ANIM_PAUSED);
        }
    }
    return trap_result;
}
