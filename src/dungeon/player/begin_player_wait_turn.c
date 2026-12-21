#include "shared/game_state.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/player/familiar_frames.h"





/* Reset state, update control flags, and select the entity's directional sprite. */
void begin_player_wait_turn(ActorRecord *state, ObjectPosition *mode, SpriteFrameState *sprite, ActorRecord *entity) {
    u8 *direction_entry;
    u8 *direction_table;
    void *entity_arg;
    GameWork *flags;
    s32 initial_state;

    initial_state = 0x1C;
    state->action_id = initial_state;
    flags = &g_game_work;
    state->action_phase = 0;
    state->unk_8C.handler = 0;
    if ((GAME_STATE->log.head.flags & 2) || ((flags->buttons & 0x20) && check_action_available_without_nearby_actor() != 0)) {
        g_dungeon_status.flags = (u16)(g_dungeon_status.flags | 0x80);
    }
    entity_arg = entity;
    append_packed_action_record(entity_arg, 0x10, 0, 0);

    if (entity->flags1C & ACTOR_CARRYING) {

        direction_table = (u8 *)&player_carry_frames;
    } else {

        direction_table = player_wait_frames;
    }
    sprite->frameTable = direction_table;

    initial_state = ((s32)(g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7;
    direction_entry = direction_table + initial_state;
    set_sprite_animation_frame(sprite, *direction_entry, 0, 1);
}
