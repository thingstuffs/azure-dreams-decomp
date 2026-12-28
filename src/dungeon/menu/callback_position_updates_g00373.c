#include "shared/audio_commands.h"
#include "dungeon/menu/callback_position_updates_g00373.h"
#include "dungeon/menu.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Moves the current value toward its selected target and updates the object state. */
void step_menu_row_rotation(DungeonMenuSetupBody *menu, s32 unused_coord, s32 unused_y) {
    MenuTableSetup *state;
    u32 flags;
    s32 current;
    s32 target;
    s32 delta;
    u32 mode;
    MenuDisplayNode *handle;
    MenuDisplayNode *result;

    state = &menu->tables;
    flags = menu->display_flags;
    current = state->vectors[1].position.rotation_y;
    /* BYTES: The flag bit is itself the byte offset; every index form shifts it first. */
    target = *(s16 *)((u8 *)dungeon_menu_slot_callbacks.display_rotations + (flags & 2));
    delta = target - current;

    if (delta < 0) {
        if (delta >= -0x80) {
            current = target;
        } else {
            current -= 0x80;
        }
    } else {
        if (delta < 0x81) {
            current = target;
        } else {
            current += 0x80;
        }
    }

    if (current != target) {
        menu->moving = 1;
        handle = menu->tables.nodes;
        mode = 0;
    } else {
        mode = menu->display_flags;
        handle = menu->tables.nodes;
        mode = mode >> 1;
        mode ^= 1;
        mode = mode % 2;
    }
    result = link_indexed_entry_chain(handle, mode);
    /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
    do {
        /* The head display node sits in the node's sprite slot; draw_tinted_node_sprites reads it back as a node. */
        dungeon_menu_object->sprite = (SpriteFrameState *)result;
    } while (0);
    set_menu_part_rotations(state, current);
}

/* Move toward the indexed position, then apply the pending index once settled. */
void slide_hud_to_display_position(DungeonMenuSetupBody *menu)
{
    s32 coord;
    s32 delta_x;
    s32 delta_y;
    s32 biased_dx;
    s32 biased_dy;
    s32 target_y;
    s32 index;
    s16 target_x;
    UnsignedPair16 *positions;
    MenuDisplayNode *holder;
    MenuDisplayBlock *position;
    UnsignedPair16 *target;

    positions = menu_display_target_positions;
    index = menu->display_flags;
    holder = menu->tables.nodes;
    target = &positions[index];
    target_x = target->x;
    target_y = target->y;
    position = holder->block;
    menu->moving = 0;
    delta_x = target_x - position->fields.x;
    if (delta_x != 0) {
        menu->moving = 1;
        coord = position->fields.x;
        biased_dx = delta_x > 0 ? delta_x + 3 : delta_x - 3;
        position->fields.x = coord + (biased_dx >> 2);
    }
    delta_y = (s16)target_y - position->fields.y;
    if (delta_y != 0) {
        menu->moving = 1;
        coord = position->fields.y;
        biased_dy = delta_y > 0 ? delta_y + 3 : delta_y - 3;
        position->fields.y = coord + (biased_dy >> 2);
    }
    step_menu_row_rotation(menu, coord, target_y);
    if (menu->moving != 0) {
        return;
    }
    if (menu->display_flags == menu->target_display_flags) {
        return;
    }
    if ((menu->target_display_flags ^ menu->display_flags) & 2) {
        SD_Call(AUDIO_CURSOR_SLIDE);
    }
    menu->display_flags = menu->target_display_flags;
}

/* Updates the low flag bits and activity field from the referenced state. */
void set_menu_display_flags_from_cycle_index(DungeonMenuSetupBody *menu) {
    s32 state_or_flags;
    s32 flag_value;

    menu->switched_off = 0;
    state_or_flags = *menu->cycle_index_ptr;
    flag_value = 1;
    if (state_or_flags == 0) {
        state_or_flags = menu->target_display_flags;
        state_or_flags |= 3;
    } else if (state_or_flags == flag_value) {
        state_or_flags = menu->target_display_flags;
        flag_value = ~2;
        state_or_flags |= 1;
        state_or_flags &= flag_value;
    } else {
        state_or_flags = menu->target_display_flags;
        menu->switched_off = flag_value;
        flag_value = ~1;
        state_or_flags &= flag_value;
        flag_value = ~2;
        state_or_flags &= flag_value;
    }
    menu->target_display_flags = state_or_flags;
}

/* Advances the menu's referenced cycle index modulo three and updates its activity flags. */
void advance_wrapped_cycle_index(void) {
    s32 *cycleIndexToWrap;
    s32 *cycleIndexToIncrement;
    s32 incrementedIndex;
    DungeonMenuSetupBody *cycleState;

    cycleState = NODE_BODY(dungeon_menu_object);
    cycleIndexToIncrement = cycleState->cycle_index_ptr;
    *cycleIndexToIncrement += 1;
    cycleIndexToWrap = cycleState->cycle_index_ptr;
    incrementedIndex = *cycleIndexToWrap;
    *cycleIndexToWrap = incrementedIndex % 3;
    set_menu_display_flags_from_cycle_index(cycleState);
}

/* Runs callbacks for slots 1 through 7, then processes the object and its final callback. */
void update_dungeon_menu_object(DungeonMenuSetupBody *menu) {
    s32 slot;
    FinalFunc final_callback;

    for (slot = 1; slot < 8; slot++) {
        dungeon_menu_slot_callbacks.slot_updates[slot - 1](menu, &menu->tables.nodes[slot]);
    }
    slide_hud_to_display_position(menu);
    final_callback = menu->final_callback;
    if (final_callback != 0) {
        final_callback(menu);
    }
}
