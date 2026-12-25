#include "dungeon/actor/lifecycle.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/node.h"
#include "dungeon/actor/object.h"
#include "shared/sprite_frame_state.h"



#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/effect.h"


/* Resets object state, runs object setup, and updates property and status flags. */
void begin_actor_fade_draw(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *sprite, ActorRecord *actor) {
    void *object;

    body->action_id = ACTOR_STATE_FADE_IN;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    body->action_timer = 0;
    object = NODE_HEADER(body);
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    unlink_node(object);
    register_node(object, process_linked_states_mode_zero);
    sprite->color.c.code = 0;
    sprite->color.c.b = 0;
    sprite->color.c.g = 0;
    sprite->color.c.r = 0;
    sprite->tpage_abr = BLEND_ADD;
    sprite->clut -= CLUT_ROWS(2);
    actor->flags1C |= ACTOR_NO_STATUS_TINT;
}
