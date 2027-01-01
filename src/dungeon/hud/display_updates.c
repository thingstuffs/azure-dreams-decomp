/* Move and rotate the dungeon HUD, switch display styles and update the individual slots. */
/* Move and rotate the dungeon HUD, switch display styles and update the individual slots. */
#include "shared/audio_commands.h"
#include "dungeon/hud/display_updates.h"
#include "dungeon/menu.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/hud/display_setup.h"

#define HUD_STYLE_COUNT (TOWER_HUD_OFF + 1)

static __inline__ void install_menu_display_chain(DungeonMenuSetupBody *menu, s32 use_alt_order) {
    dungeon_menu_object->sprite = (SpriteFrameState *)link_indexed_entry_chain(
        menu->tables.nodes, use_alt_order);
}

/* Turns the menu parts toward the angle that the display flags select, by up to 0x80 a tick, and picks the drawing
 * order. */
void step_menu_row_rotation(DungeonMenuSetupBody *menu, s32 unused_coord, s32 unused_y) {
    MenuTableSetup *tables;
    s32 current;
    const s16 *rotation;
    s32 target;
    s32 delta;

    tables = &menu->tables;
    current = tables->vectors[1].position.rotation_y;
    rotation = &dungeon_menu_slot_callbacks.display_rotations[(menu->display_flags & HUD_DISPLAY_ROTATION_BIT) >> 1];
    target = *rotation;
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
        install_menu_display_chain(menu, 0);
    } else {
        u32 mode = menu->display_flags;

        install_menu_display_chain(menu, ((mode >> 1) ^ 1) & 1);
    }
    set_menu_part_rotations(tables, current);
}

/* Move toward the indexed position, then apply the pending index once settled. */
void slide_hud_to_display_position(DungeonMenuSetupBody *menu) {
    s32 coord;
    s32 delta_x;
    s32 delta_y;
    s32 biased_dx;
    s32 biased_dy;
    s32 target_y;
    s32 index;
    s16 target_x;
    UnsignedPair16 *positions;
    MenuDisplayNode *base_node;
    MenuDisplayBlock *position;
    UnsignedPair16 *target;

    positions = menu_display_target_positions;
    index = menu->display_flags;
    base_node = menu->tables.nodes;
    target = &positions[index];
    target_x = target->x;
    target_y = target->y;
    position = base_node->block;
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
    if ((menu->target_display_flags ^ menu->display_flags) & HUD_DISPLAY_ROTATION_BIT) {
        SD_Call(AUDIO_CURSOR_SLIDE);
    }
    menu->display_flags = menu->target_display_flags;
}

/* Set the low two display bits to 3 for cycle index 0 or 1 for index 1. Otherwise clear both bits and mark the menu
 * switched off. */
void set_menu_display_flags_from_cycle_index(DungeonMenuSetupBody *menu) {
    s32 state_or_flags;
    s32 flag_value;

    menu->switched_off = 0;
    state_or_flags = *menu->cycle_index_ptr;
    flag_value = TOWER_HUD_ROTATION_CLEAR; /* The off branch reuses this 1 for switched_off. */
    if (state_or_flags == TOWER_HUD_ROTATION_SET) {
        state_or_flags = menu->target_display_flags;
        state_or_flags |= HUD_DISPLAY_ROTATED_VISIBLE;
    } else if (state_or_flags == flag_value) {
        state_or_flags = menu->target_display_flags;
        flag_value = ~HUD_DISPLAY_ROTATION_BIT;
        state_or_flags |= HUD_DISPLAY_VISIBLE_BIT;
        state_or_flags &= flag_value;
    } else {
        state_or_flags = menu->target_display_flags;
        menu->switched_off = flag_value;
        flag_value = ~HUD_DISPLAY_VISIBLE_BIT;
        state_or_flags &= flag_value;
        flag_value = ~HUD_DISPLAY_ROTATION_BIT;
        state_or_flags &= flag_value;
    }
    menu->target_display_flags = state_or_flags;
}

/* Cycles through the three tower display styles and sets the menu display flags for the new style. */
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
    *cycleIndexToWrap = incrementedIndex % HUD_STYLE_COUNT;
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
    if (final_callback != NULL) {
        final_callback(menu);
    }
}
