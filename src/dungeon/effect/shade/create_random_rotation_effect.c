#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/shade.h"


#include "dungeon/effect/sprite/shared_entries.h"

/* Creates an effect with a selected appearance, random rotation, and a directional offset. */
void *create_random_rotation_effect(ColorCyclingBurstEffect *source, ObjectPosition *origin, s32 direction)
{
    s16 variant;
    s32 object_type;
    s16 offset_angle;
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    s16 radius;
    VerticalDriftBody *effect_state;
    ObjectPosition *position;

    object_type = 0x212;
    offset_angle = direction;
    effect = allocate_flagged_object_node(object_type);
    if (effect != NULL) {
        /* In this overlay the callback address resolves to update_vertical_drift_effect. */
        effect->update_callback = update_orbit_projectile_trail;
        effect_state = NODE_BODY(effect);
        effect_state->owner = source->owner;
        effect_state->age = 0;
        effect_state->unk_06 = 0;

        sprite = effect->sprite;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= 0x60;
        sprite->flags |= SPRITE_OWN_CLUT;

        variant = (s16)source->color_step % 4;

        switch (variant) {
        case 0:
            sprite->clut = 0x7DCF;
            break;
        case 1:
            sprite->clut = 0x7E00;
            break;
        case 2:
            sprite->clut = 0x7E01;
            break;
        case 3:
            sprite->clut = 0x7E02;
            break;
        }
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
        sprite->angle_z = rand() % 4096;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        register_node(effect, project_sprite_chain);

        position = effect->position;
        *position = *origin;

        radius = rand() % 17 + 0x20;
        position->x.v += ((rsin(offset_angle) >> 4) * radius) << 8;
        position->y.v += ((rcos(offset_angle) >> 4) * radius) << 8;
        return effect;
    }
    return NULL;
}
