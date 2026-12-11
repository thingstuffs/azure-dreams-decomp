#include "engine/node.h"
#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"

/* Advance a timed two-state action and propagate target status flags. */
void advance_delayed_sprite_animation(void *state_data_arg, ObjectPosition *unused, SpriteFrameState *target) {
    DelayedSpellSprite *state_data = (DelayedSpellSprite *)state_data_arg;
    s16 state;
    u16 timer;
    u16 ticks_left;
    DirectionalSpell *linked_data;

    linked_data = state_data->owner;
    linked_data->flags = (s16) (linked_data->flags | 0x8000);
    state = state_data->phase;
    switch (state) {
    case 0: {
        u16 old_state;
        u16 interval;

        ticks_left = state_data->delay - 1;
        state_data->delay = ticks_left;
        if ((ticks_left << 0x10) <= 0) {
            register_node(state_data_arg - 0x20, project_sprite_chain);
            old_state = state_data->phase;
            interval = state_data->interval;
            state_data->delay = interval;
            state_data->phase = old_state + 1;
        }
        break;
    }
    case 1: {
        timer = state_data->delay;
        state_data->delay = (u16) (timer - 1);
        if ((timer << 0x10) <= 0) {
            advance_sprite_animation_and_textures(target);
            state_data->delay = (u16) state_data->interval;
        }
        if (target->flags & 0x6000) {
            NODE_HEADER(state_data)->flags |= 0x8000;
            object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        }
        break;
    }
    }
}
