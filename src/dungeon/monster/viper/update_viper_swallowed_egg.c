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
void update_viper_swallowed_egg(ViperTimedEffectBody *effect, ObjectPosition *position, SpriteFrameState *visual,
                                ActorRecord *unused_actor) {
    u16 scale;

    effect->timer--;

    switch (effect->state) {
    case VIPER_SWALLOW_BEGIN:
        if (visual->flags & SPRITE_OFFSCREEN) {
            effect->state = VIPER_SWALLOW_END;
            return;
        }
        effect->timer = 3;
        effect->state++;
                        /* fall through */
    case VIPER_SWALLOW_SHRINK:
        scale = visual->scale_y - 0x50;
        visual->scale_x = visual->scale_y = scale;
        if (effect->timer < 0) {
            effect->timer = 2;
            effect->state++;
        }
        return;
    case VIPER_SWALLOW_SINK:
        position->z.v += WORLD_UNITS(5) / 2;
        scale = visual->scale_y - 0x80;
        visual->scale_x = visual->scale_y = scale;
        if (effect->timer < 0) {
            effect->state++;
        }
        return;
    case VIPER_SWALLOW_END:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        return;
    }
}
