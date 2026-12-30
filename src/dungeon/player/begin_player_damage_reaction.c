#include "shared/actor_status_ids.h"
#include "shared/actor_status.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "engine/entity.h"
#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/actor/state_ids.h"
#include "shared/actor_status_flags.h"

/* Start recoil with the normal or effect damage pose, end carrying and give the player a one-in-two chance to clear
 * sleep, paralysis and confusion. */
void begin_player_damage_reaction(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    s32 hurt_mask;
    u8 *direction_entry;
    s32 hurt_mask_2;
    u8 *direction_table;

    player->damage_reaction_flags &= 0xFFFF & ~PLAYER_DAMAGE_REACTION_DUE;
    hurt_mask = ACTOR_HURT_BY_EFFECT;
    if (actor->creature.state_flags & hurt_mask) {
        direction_table = player_damage_frames_2;
    } else {
        direction_table = player_damage_frames;
    }
    sprite->frameTable = direction_table;
    direction_entry = direction_table + VIEW_DIRECTION(actor->creature.facing);
    set_sprite_animation_frame(sprite, *direction_entry, 0, PLAYER_SPRITE_SLOT);
    player->actor.action_id = ACTOR_STATE_RECOIL;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = NULL;
    clear_player_linked_action_flags();
    if (!(generate_random_value() & 1)) {
        end_actor_status_effects(actor, STATUS_SLEEP);
        end_actor_status_effects(actor, STATUS_PARALYSIS);
        end_actor_status_effects(actor, STATUS_CONFUSION);
    }
    hurt_mask_2 = ACTOR_HURT_BY_EFFECT;
    if (actor->creature.state_flags & hurt_mask_2) {
        player->actor.action_timer = pending_player_damage_kind;
    }
}
