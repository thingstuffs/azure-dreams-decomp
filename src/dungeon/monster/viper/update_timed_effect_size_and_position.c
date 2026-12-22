#include "dungeon/actor/actor_page.h"
#include "common.h"
#include "shared/entity.h"
#include "dungeon/monster/viper/effect.h"
#include "shared/object_node.h"
#include "dungeon/monster/viper.h"

/*
 * Shrinks the sprite in staged steps, moves it vertically in state 2, and marks the effect for
 * removal in state 3.
 */
void update_timed_effect_size_and_position(ViperTimedEffectBody *effect, ObjectPosition *position, SpriteFrameState *visual, ActorRecord *unused_actor)
{
    s32 state;
    u16 size_or_state;

    state = effect->state;
    effect->timer--;

    switch (state) {
    case 0:
        if (visual->flags & SPRITE_OFFSCREEN) {
            effect->state = 3;
            return;
        }
        effect->timer = 3;
        effect->state++;
                        /* fall through */
    case 1:
        size_or_state = visual->scale_y - 0x50;
        visual->scale_x = visual->scale_y = size_or_state;
        if (effect->timer < 0) {
            state = 2;
            effect->timer = state; effect->state++;
        }
        return;
    case 2:
        position->z.v += 0x28000;
        size_or_state = visual->scale_y - 0x80;
        visual->scale_x = visual->scale_y = size_or_state;
        if (effect->timer < 0) {
            effect->state++;
        }
        return;
    case 3:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        return;
    }
}
