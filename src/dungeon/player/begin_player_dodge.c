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

/* Starts the player's dodge: saves the facing and turns to the active actor. Off screen it only clears
 * ACTOR_ATTACK_DODGED. */
void begin_player_dodge(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                        ActorRecord *actor) {
    u16 facing_flags;
    SpriteFrameState *target;

    if (sprite->flags & SPRITE_OFFSCREEN) {
        actor->creature.property_flags &= ~ACTOR_ATTACK_DODGED;
        return;
    }
    player->actor.action_id = PLAYER_STATE_DODGE;
    player->actor.action_phase = HOP_RETURN_WAIT;
    player->actor.action_callback.handler = NULL;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    player->actor.action_timer = 16;
    sprite->frameTable = actor_attack_frames;
    set_sprite_animation_frame(sprite, actor_attack_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                               PLAYER_SPRITE_SLOT);
    target = NODE_HEADER(g_dungeon_status.active_actor)->sprite;
    player->saved_facing = actor->creature.facing;
    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                                                                  sprite->tile_y, target->tile_x, target->tile_y,
                                                                  &facing_flags);
}
