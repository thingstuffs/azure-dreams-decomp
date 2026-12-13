#include "common.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/minigame/effect.h"
#include "shared/object_node.h"

/* Copies an entry's record, decrements its count, and flags exhaustion. */
void copy_scene_effect_until_timer_expires(SceneEffectCopyObject *entry, ObjectPosition *out_record, struct SpriteFrameState *sprite)
{
    ObjectPosition *source_record;
    u16 remaining;

    advance_sprite_animation_and_textures(sprite);
    source_record = entry->source;
    *out_record = *source_record;

    remaining = entry->timer - 1;
    entry->timer = remaining;
    if ((remaining << 16) <= 0) {
        NODE_HEADER(entry)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
