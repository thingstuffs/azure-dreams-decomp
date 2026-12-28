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
void advance_delayed_sprite_animation(DelayedSpellSprite *state_data, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 timer;
    DirectionalSpell *linked_data;

    linked_data = state_data->owner;
    linked_data->flags |= SPELL_PART_ALIVE;
    switch (state_data->phase) {
    case 0: {
        state_data->delay--;
        if (state_data->delay <= 0) {
            register_node(NODE_HEADER(state_data), project_sprite_chain);
            state_data->delay = state_data->interval; state_data->phase++;
        }
        break;
    }
    case 1: {
        timer = state_data->delay--;
        if (timer <= 0) {
            advance_sprite_animation_and_textures(sprite);
            state_data->delay = state_data->interval;
        }
        if (sprite->flags & SPRITE_ANIM_DONE) {
            NODE_MARK_REMOVE(state_data);
        }
        break;
    }
    }
}
