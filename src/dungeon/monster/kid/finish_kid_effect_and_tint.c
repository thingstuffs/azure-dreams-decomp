#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "dungeon/monster/kid.h"
#include "engine/node.h"

#include "dungeon/data.h"

/* Processes input, then blends three state channels toward 0x80 and marks completion. */
void finish_kid_effect_and_tint(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    GameWork *fade_state = &g_game_work;

    if (task->phase == 0) {
        kid_effect_sprite_source = sprite->source;
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 0x10;
            task->phase++;
            return;
        }
    } else {
        fade_state->view.tint.parts.tint_r = (fade_state->view.tint.parts.tint_r +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_r) / task->ticks));
        fade_state->view.tint.parts.tint_g = (fade_state->view.tint.parts.tint_g +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_g) / task->ticks));
        fade_state->view.tint.parts.tint_b = (fade_state->view.tint.parts.tint_b +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_b) / task->ticks));

        task->ticks--;
        if ((s16)task->ticks <= 0) {
            NODE_MARK_REMOVE(task);
        }
    }
}
