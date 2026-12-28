#include "engine/node.h"
#include "common.h"
#include "dungeon/actor/effect.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"

/* ActorRecord.action_phase of the fade-in. */
enum ActorFadeInPhase {
    ACTOR_FADE_IN_BRIGHTEN = 0, /* set the neutral colour, then count eight ticks */
    ACTOR_FADE_IN_HOLD = 1, /* wait eight ticks more, then draw it solid */
};

/* Restores neutral color, then counts down and finalizes the effect. */
s32 update_actor_fade_in(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 phase = actor->action_phase;
    ObjectNodeHeader *owner;

    switch (phase) {
    case ACTOR_FADE_IN_BRIGHTEN:
        sprite->color.c.code++;
        sprite->color.c.r += (COLOR_NEUTRAL_LEVEL - sprite->color.c.r) / sprite->color.c.code;
        sprite->color.c.g += (COLOR_NEUTRAL_LEVEL - sprite->color.c.g) / sprite->color.c.code;
        sprite->color.c.b += (COLOR_NEUTRAL_LEVEL - sprite->color.c.b) / sprite->color.c.code;
        if (sprite->color.c.code >= 8) {
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            actor->action_phase++;
        }
        return 0;
    case ACTOR_FADE_IN_HOLD:
        sprite->color.c.code--;
        if (sprite->color.c.code != 0) {
            return 0;
        }
        owner = NODE_HEADER(actor);
        unlink_node(owner);
        sprite->clut += CLUT_ROWS(2);
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        register_node(owner, project_sprite_chain);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        return 1;
    default:
        return 0;
    }
}
