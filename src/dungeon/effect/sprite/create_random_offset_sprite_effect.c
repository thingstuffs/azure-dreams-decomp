#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"

struct Dst;
struct Elem;

void func_8002418C(void *object_ref, void *unused, void *state);
#include "shared/sprite_source.h"
#include "dungeon/effect/sprite/rising_entries.h"

/* Creates and initializes an effect with a randomized offset from the source position. */
void create_random_offset_sprite_effect(SpiralEffectController *owner, ObjectPosition *source_pos)
{
    s32 random_offset;
    SpriteFrameState *sprite;
    int color;
    ObjectPosition *effect_pos;
    ObjectNodeHeader *effect;
    GrowingSparkBody *spark;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        effect->update_callback = &func_8002418C;
        sprite = effect->sprite;
        spark = NODE_BODY(effect);
        spark->owner = owner;
        color = 0x80;
        sprite->color.c.b = color;
        sprite->color.c.g = color;
        sprite->color.c.r = color;
        select_record_entry_and_value(sprite, rising_sprite_entries, 0);
        sprite->scale_y = 0x1800;
        sprite->scale_x = 0x1800;
        sprite->clut = 0x7E0B;
        sprite->tpage_abr =
            (u16)(sprite->tpage_abr | 0x60);
        sprite->flags =
            (u16)(sprite->flags | (SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT));
        register_node(effect, project_sprite_chain);
        effect_pos = effect->position;
        rand();
        effect_pos->x.w.i =
            (u16)source_pos->x.w.i;
        effect_pos->y.w.i =
            (u16)source_pos->y.w.i;
        random_offset = rand();
        effect_pos->z.w.i =
            (s16)(((u16)source_pos->z.w.i - 0x20) -
                  (random_offset % 16));
    }
}
