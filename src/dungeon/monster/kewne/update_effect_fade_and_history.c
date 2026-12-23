#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/kewne.h"


/* Updates an effect's color fade and delayed position history. */
void update_effect_fade_and_history(SpriteTrailHistory *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 trail_length;
    s32 sample_index;

    sprite->source = effect->source_sprite->source;
    sprite->flags =
        effect->source_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

    if (effect->fade_in_done == 0) {
        trail_length = effect->delay;
        if (sprite->color.c.r < (0x80 >> trail_length)) {
            sprite->color.word += 0x101010;
        } else {
            effect->fade_in_done++;
        }
    } else if (sprite->color.c.r != 0) {
        sprite->color.word += -0x80808;
    } else {
        NODE_MARK_REMOVE(effect);
    }

    position->x.w.i = effect->x_history[0];
    position->y.w.i = effect->y_history[0];
    position->z.w.i = effect->z_history[0];

    sample_index = 0;
    if (effect->delay > 0) {
        do {
            effect->x_history[sample_index] = effect->x_history[sample_index + 1];
            effect->y_history[sample_index] = effect->y_history[sample_index + 1];
            effect->z_history[sample_index] = effect->z_history[sample_index + 1];
            sample_index++;
        } while (sample_index < effect->delay);
    }

    effect->x_history[sample_index] = effect->source_position->x.w.i;
    effect->y_history[sample_index] = effect->source_position->y.w.i;
    effect->z_history[sample_index] = effect->source_position->z.w.i;
}
