#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#ifndef NULL
#define NULL 0
#endif


/* Starts action 0x24, clears linked action flags, doubles movement time, and selects its animation. */
void begin_wake_nearby_monsters(ActorRecord *state_ptr, ObjectPosition *unused_position, SpriteFrameState *target_ptr, ActorRecord *angle_ptr) {
    u16 flags;
    s32 index;
    u8 *table;

    flags = state_ptr->unk_A0.parts.high;
    state_ptr->action_id = 0x24;
    state_ptr->action_phase = 0;
    state_ptr->unk_8C.address = NULL;
    state_ptr->unk_A0.parts.high = flags & 0xFEFF;
    clear_player_linked_action_flags();

    g_dungeon_status.movement_frames_left = g_dungeon_status.movement_frames_left * 2;
    table = &player_wake_monsters_start_direction_frames[0];
    target_ptr->frameTable = table;

    index = ((g_game_work.view.camera_rotation.parts.viewAngle + angle_ptr->facing + 0x100) >> 9) & 7;
    set_sprite_animation_frame(target_ptr, table[index], 0, 1);
}
