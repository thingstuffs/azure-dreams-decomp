#include "common.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/minigame/effect.h"
#include "shared/object_node.h"

/* Keeps the effect at its source's position while its animation runs, and removes it when the timer expires. */
void follow_source_position_until_timer_expires(SceneEffectCopyObject *effect, ObjectPosition *position,
                                                struct SpriteFrameState *sprite) {
    ObjectPosition *source_record;

    advance_sprite_animation_and_textures(sprite);
    source_record = effect->source;
    *position = *source_record;

    effect->timer--;
    if (effect->timer <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
