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

/* When the animation ends or the sprite is off screen, unlinks it, restores the view tint over 16 updates and
 * removes the effect. */
void play_replacement_effect_and_restore_tint(MonsterTintTransition *task, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;

    if (task->phase == MONSTER_TINT_PLAY_OVERLAY) {
        replacement_effect_sprite_source = sprite->source;
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 16;
            task->phase++;
            return;
        }
    } else {
        game_work->view.tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.r) / task->ticks;
        game_work->view.tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.g) / task->ticks;
        game_work->view.tint.parts.b +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.b) / task->ticks;

        task->ticks--;
        if (task->ticks <= 0) {
            NODE_MARK_REMOVE(task);
        }
    }
}
