/* Healing or recoil for a pending HP change. */
#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

static void apply_actor_delta_and_cap_value(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                            ActorRecord *actor);

/* Applies a pending HP gain and returns 0; otherwise starts ACTOR_STATE_RECOIL, with the given frames unless
 * paralyzed, and returns 1. */
s32 apply_healing_or_begin_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  u8 *direction_frames) {
    if (body->creature.hp_delta > 0) {
        apply_actor_delta_and_cap_value(body, position, sprite, body);
        return 0;
    }
    g_dungeon_status.pending_display_owner = NODE_HEADER(body);
    body->action_id = ACTOR_STATE_RECOIL;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    if (direction_frames != NULL) {
        if (!(body->creature.state_flags & ACTOR_PARALYZED)) {
            sprite->frameTable = direction_frames;
            select_sprite_entry(sprite, *(direction_frames + VIEW_DIRECTION(body->creature.facing)), 0);
        }
    }
    return 1;
}

/* Applies the actor's hp_delta to its HP, then caps HP at max_hp; the first three arguments are unused. */
static void apply_actor_delta_and_cap_value(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                            ActorRecord *actor) {
    u8 limit;

    (void)body;
    (void)position;
    (void)sprite;
    apply_actor_hp_delta(actor);
    limit = actor->creature.max_hp;
    if (limit < actor->creature.hp) {
        actor->creature.hp = limit;
    }
}
