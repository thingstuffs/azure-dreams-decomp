#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/shade.h"


#include "dungeon/effect/sprite/shared_entries.h"
#include "shared/direction.h"
#include "dungeon/effect.h"

enum { BURST_PALETTE_COUNT = 4 };

/* Creates an effect with a selected appearance, random rotation, and a directional offset. */
void *create_random_rotation_effect(ColorCyclingBurstEffect *source, ObjectPosition *origin, s16 direction)
{
    s16 variant;
    s16 offset_angle;
    ObjectNodeHeader *effect;
    SpriteFrameState *sprite;
    s16 radius;
    VerticalDriftBody *effect_state;
    ObjectPosition *position;

    offset_angle = direction;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = update_vertical_drift_effect;
        effect_state = NODE_BODY(effect);
        effect_state->owner = source->owner;
        effect_state->age = 0;
        effect_state->unk_06 = 0;

        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_OWN_CLUT;

        variant = source->color_step % BURST_PALETTE_COUNT;

        switch (variant) {
        case 0:
            sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
            break;
        case 1:
            sprite->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
            break;
        case 2:
            sprite->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
            break;
        case 3:
            sprite->clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
            break;
        }
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
        sprite->angle_z = rand() % ANGLE_FULL_TURN;
        sprite->scale_x = sprite->scale_y = ONE;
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
