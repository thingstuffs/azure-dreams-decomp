#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/position.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/actor/state_ids.h"
#include "shared/actor_status_flags.h"


/* Start the player's defeat: clear status flags, stop the player's horizontal motion, center them on the tile and
 * count a pending action. */
void begin_player_defeat(ActorRecord *player_actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    sprite->frameTable = player_defeat_direction_frames;
    set_sprite_animation_frame(sprite, player_defeat_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
        PLAYER_SPRITE_SLOT);
    player_actor->action_id = ACTOR_STATE_DEFEAT;
    player_actor->action_phase = 0;
    player_actor->action_callback.handler = 0;
    clear_player_linked_action_flags();
    actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP | ACTOR_CONFUSED | ACTOR_ANGRY);
    motion->velocity_x.v = motion->velocity_y.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
