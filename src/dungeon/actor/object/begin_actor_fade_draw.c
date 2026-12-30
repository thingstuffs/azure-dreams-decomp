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

/* Starts an actor's fade in: clears its color, blends it additively and counts a pending action. */
void begin_actor_fade_draw(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *sprite,
                           ActorRecord *actor) {
    ObjectNodeHeader *draw_node;

    body->action_id = ACTOR_STATE_FADE_IN;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    body->action_timer = 0;
    draw_node = NODE_HEADER(body);
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    unlink_node(draw_node);
    register_node(draw_node, draw_linked_sprites_with_zero_depth_adjustment);
    sprite->color.c.cd = 0;
    sprite->color.c.b = 0;
    sprite->color.c.g = 0;
    sprite->color.c.r = 0;
    sprite->tpage_abr = BLEND_ADD;
    sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
    actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
}
