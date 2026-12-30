#include "engine/node.h"
#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"

/* Draws a spell sprite after a delay, steps its animation at intervals and removes it at the end; keeps the spell
 * marked alive. */
void update_delayed_sprite_animation(DelayedSpellSprite *body, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite) {
    s16 timer;
    TimedSpellBody *spell;

    spell = body->owner;
    spell->particle_flags |= SPELL_PART_ALIVE;
    switch (body->phase) {
    case SLED_SPRITE_WAIT:
        body->delay--;
        if (body->delay <= 0) {
            register_node(NODE_HEADER(body), project_sprite_chain);
            body->delay = body->interval;
            body->phase++;
        }
        break;
    case SLED_SPRITE_ANIMATE:
        timer = body->delay--;
        if (timer <= 0) {
            advance_sprite_animation_and_textures(sprite);
            body->delay = body->interval;
        }
        if (sprite->flags & SPRITE_ANIM_DONE) {
            NODE_MARK_REMOVE(body);
        }
        break;
    }
}
