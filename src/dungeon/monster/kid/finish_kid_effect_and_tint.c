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

/* Plays the replacement effect's animation, then eases the view tint back to neutral over 16 frames and marks the
 * task for removal. */
void play_replacement_effect_and_restore_tint(MonsterTintTransition *task, ObjectPosition *unused_position, SpriteFrameState *sprite)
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
        fade_state->view.tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - fade_state->view.tint.parts.r) / task->ticks;
        fade_state->view.tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - fade_state->view.tint.parts.g) / task->ticks;
        fade_state->view.tint.parts.b +=
            (COLOR_NEUTRAL_LEVEL - fade_state->view.tint.parts.b) / task->ticks;

        task->ticks--;
        if (task->ticks <= 0) {
            NODE_MARK_REMOVE(task);
        }
    }
}
