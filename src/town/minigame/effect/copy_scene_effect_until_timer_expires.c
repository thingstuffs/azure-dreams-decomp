#include "common.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/minigame/effect.h"
#include "shared/object_node.h"

/* Copies an entry's record, decrements its count, and flags exhaustion. */
void copy_scene_effect_until_timer_expires(SceneEffectCopyObject *effect, ObjectPosition *position, struct SpriteFrameState *sprite)
{
    ObjectPosition *source_record;

    advance_sprite_animation_and_textures(sprite);
    source_record = effect->source;
    *position = *source_record;

    effect->timer--;
    if ((s16)effect->timer <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
