#include "common.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "engine/script.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/map.h"
#include "town/map/motion.h"
#include "shared/sprite_source.h"
#include "town/person.h"

/* TownObjectRecord.phase of update_random_idle_wander, also kept as the previous state. */
enum WanderPhase {
    WANDER_CHOOSE = 0,
    WANDER_IDLE_A = 0x40, /* never entered, see the choice */
    WANDER_IDLE_B = 0x60,
    WANDER_IDLE_B_FINISH = 0x61,
    WANDER_IDLE_C = 0x80,
    WANDER_WALK = 0xA0, /* one tile */
    WANDER_FINISH = 0xF0, /* wait for the end of the animation */
};

/* Updates random idle actions, bounded wandering, and sprite animation. */
void update_random_idle_wander(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite,
                               s32 unused_context) {
    SpriteSourceEntry *anim_script;
    s16 *x_steps;
    s16 *y_steps;
    s16 *step_y;
    s16 *step_x;
    s32 state;
    s16 timer;
    s32 roll_or_step_index;
    s32 direction_index;
    s32 candidate_x_offset;
    s32 candidate_y_offset;
    s32 walk_ticks;

    anim_script = NULL;
    if (is_runtime_script_or_map_change_pending() != 0 &&
        check_town_target_and_callback(actor) != 0) {
        if (!(actor->tail.wander.sound_played & 1)) {
            SD_Call(AUDIO_TOWN_WANDERER_INTERACTION);
            actor->tail.wander.sound_played |= 1;
        }
    } else {
        actor->tail.wander.sound_played &= -2;
    }
    advance_sprite_animation_and_textures(sprite);
    state = actor->phase;
    timer = --actor->timer;

    switch (state) {
    case WANDER_CHOOSE:
        roll_or_step_index = rand() & 0xF;
        if ((roll_or_step_index < 4) && (actor->tail.wander.previous_state == WANDER_IDLE_A)) {
            roll_or_step_index += 4;
        }
        actor->timer = (rand() & 0x1F) + 0x28;
        if (roll_or_step_index < 4) {
            anim_script = town_wander_state_64_start_sprites;
            actor->phase = WANDER_IDLE_A;
        }
        /* BUG: an else is missing before this test. A roll of 0 to 3 also takes the arm below 8, which replaces
         * the state and sprites just set, so WANDER_IDLE_A is never entered here. */
        if (roll_or_step_index == 4) {
            actor->tail.wander.direction = rand() & 1;
            anim_script = town_wander_state_96_start_sprites;
            actor->phase = WANDER_IDLE_B;
        } else if (roll_or_step_index < 8) {
            actor->tail.wander.direction = rand() & 1;
            anim_script = town_wander_state_128_start_sprites;
            actor->phase = WANDER_IDLE_C;
        } else {
            x_steps = dir_step_x;
            y_steps = dir_step_y;
            for (;;) {
                direction_index = rand() & 3;
                candidate_x_offset = actor->tail.wander.tile_offset_x + x_steps[direction_index * 2];
                candidate_x_offset = abs(candidate_x_offset);
                roll_or_step_index = direction_index * 2;
                if (candidate_x_offset >= 2) {
                    continue;
                }
                candidate_y_offset = actor->tail.wander.tile_offset_y + y_steps[direction_index * 2];
                candidate_y_offset = abs(candidate_y_offset);
                if (candidate_y_offset < 2) {
                    break;
                }
            }
            walk_ticks = 64;
            step_x = &dir_step_x[direction_index * 2];
            step_y = &dir_step_y[direction_index * 2];
            actor->timer = walk_ticks;
            actor->tail.wander.tile_offset_x += *step_x;
            actor->tail.wander.tile_offset_y += *step_y;
            motion->velocity_x.v = *step_x << 16;
            motion->velocity_y.v = *step_y << 16;
            actor->phase = WANDER_WALK;
            if ((actor->tail.wander.previous_state != WANDER_WALK) ||
                ((roll_or_step_index >> 1) != actor->tail.wander.direction)) {
                actor->tail.wander.direction = roll_or_step_index >> 1;
                anim_script = town_wander_walk_sprite_sources[roll_or_step_index >> 1];
            }
        }
        actor->tail.wander.previous_state = actor->phase;
        break;
    case WANDER_IDLE_A:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            anim_script = town_wander_state_64_repeat_sprites;
        }
        if (timer > 0) {
            break;
        }
        anim_script = town_wander_state_64_finish_sprites;
        actor->phase = WANDER_CHOOSE;
        break;
    case WANDER_IDLE_B:
        if (timer > 0) {
            break;
        }
        anim_script = town_wander_state_96_finish_sprites;
        actor->phase = WANDER_IDLE_B_FINISH;
        break;
    case WANDER_IDLE_B_FINISH:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        anim_script = town_wander_state_97_finish_sprites;
        actor->phase = WANDER_FINISH;
        break;
    case WANDER_IDLE_C:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            anim_script = town_wander_state_128_repeat_sprites;
        }
        if (timer > 0) {
            break;
        }
        anim_script = town_wander_state_128_finish_sprites;
        actor->phase = WANDER_FINISH;
        break;
    case WANDER_WALK:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (actor->timer > 0) {
            break;
        }
        actor->phase = WANDER_CHOOSE;
        break;
    case WANDER_FINISH:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        actor->phase = WANDER_CHOOSE;
        break;
    }

    if (actor->tail.wander.direction != 0) {
        sprite->flags &= ~SPRITE_FLIP_X;
    } else {
        sprite->flags |= SPRITE_FLIP_X;
    }
    if (anim_script != NULL) {
        select_record_entry_and_value(sprite, anim_script, 0);
    }
}
