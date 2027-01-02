#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/player/action_handlers_data.h"

/* Starts PLAYER_STATE_WAKE_MONSTERS, clears linked action flags, doubles movement time, and selects its animation. */
void begin_wake_sleepers_by_room_index(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    u16 flags;
    u8 *table;

    flags = body->action_work.player.input_flags;
    body->action_id = PLAYER_STATE_WAKE_MONSTERS;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    body->action_work.player.input_flags = flags & ~PLAYER_WAKE_DUE;
    clear_player_linked_action_flags();

    g_dungeon_status.movement_frames_left *= 2;
    table = &player_wake_monsters_start_direction_frames[0];
    sprite->frameTable = table;

    set_sprite_animation_frame(sprite, table[VIEW_DIRECTION(actor->creature.facing)], 0, PLAYER_SPRITE_SLOT);
}
