#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "dungeon/monster/kid.h"
#include "engine/node.h"

extern s32 kid_effect_sprite_source;

/* Processes input, then blends three state channels toward 0x80 and marks completion. */
void finish_kid_effect_and_tint(MonsterTintTransition *task, ObjectPosition *context, SpriteFrameState *input)
{
    s16 frames_left;
    GameWork *fade_state = &g_game_work;

    if (task->phase == 0) {
        kid_effect_sprite_source = *(s32 *)&input->source;
        advance_sprite_animation_and_textures(input);
        if (input->flags & 0xE000) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 0x10;
            task->phase++;
            return;
        }
    } else {
        fade_state->view.tint.parts.tint_r = (u8)(fade_state->view.tint.parts.tint_r +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_r) / task->ticks));
        fade_state->view.tint.parts.tint_g = (u8)(fade_state->view.tint.parts.tint_g +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_g) / task->ticks));
        fade_state->view.tint.parts.tint_b = (u8)(fade_state->view.tint.parts.tint_b +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_b) / task->ticks));

        frames_left = task->ticks - 1;
        task->ticks = frames_left;
        if (frames_left <= 0) {
            NODE_HEADER(task)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
