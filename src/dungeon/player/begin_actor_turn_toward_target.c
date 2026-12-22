#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/object_node.h"
#include "dungeon/player.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "shared/actor_property_flags.h"
#include "dungeon/player/action_handlers_data.h"

/* Initializes the actor's action and turns it toward the current target. */
void begin_actor_turn_toward_target(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 distance;
    SpriteFrameState *target;

    if (sprite->flags & SPRITE_OFFSCREEN) {
        actor->flags14 &= ~ACTOR_ATTACK_DODGED;
        return;
    }
    player->actor.action_id = PLAYER_STATE_TURN_AND_HOP;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    player->actor.action_timer = 0x10;
    sprite->frameTable = actor_attack_frames;
    set_sprite_animation_frame(sprite, actor_attack_frames[VIEW_DIRECTION(actor->facing)], 0, 1);
    target = NODE_HEADER(g_dungeon_status.active_actor)->sprite;
    player->saved_facing = actor->facing;
    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
        sprite->tile_y, target->tile_x, target->tile_y,
        &distance);
}
