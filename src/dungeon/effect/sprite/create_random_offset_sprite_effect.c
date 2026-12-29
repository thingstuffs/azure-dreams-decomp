#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

#include "shared/sprite_source.h"
#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect.h"

/* Creates a growing spark 32 to 47 units above the source position. */
void create_random_offset_sprite_effect(SpiralEffectController *owner, ObjectPosition *source_pos)
{
    s32 random_offset;
    SpriteFrameState *sprite;
    int color;
    ObjectPosition *effect_pos;
    ObjectNodeHeader *effect;
    GrowingSparkBody *spark;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        effect->update_callback = update_growing_sprite_effect;
        sprite = effect->sprite;
        spark = NODE_BODY(effect);
        spark->owner = owner;
        color = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = color;
        select_record_entry_and_value(sprite, rising_sprite_entries, 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        sprite->clut = CLUT_ID(176, EFFECT_PALETTE_ROW_Y);
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags =
            (sprite->flags | (SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT));
        register_node(effect, project_sprite_chain);
        effect_pos = effect->position;
        rand();
        effect_pos->x.w.i =
            source_pos->x.w.i;
        effect_pos->y.w.i =
            source_pos->y.w.i;
        random_offset = rand();
        effect_pos->z.w.i =
            (((u16)source_pos->z.w.i - 0x20) -
                  (random_offset % 16));
    }
}
