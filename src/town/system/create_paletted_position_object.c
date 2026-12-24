#include "shared/entity.h"
#include "engine/node/registration.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/position_views.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/minigame/keima.h"
#include "town/person.h"
#include "town/system.h"

/* Create an object with a signed position, selected palette, and supplied settings. */
void create_paletted_position_object(s32 signed_position, s32 palette_index, KeimaState *settings, s32 field_28_value)
{
    Palette palette;
    void **palette_entries;
    void *source;
    s32 value;
    s32 negative;
    u32 tint_color;
    s32 palette_value;
    void *allocation;
    ObjectNodeHeader *object;
    EffectScaleState *effect;
    ObjectPosition *position;
    u32 aux_value;
    SpriteFrameState *primitive;

    palette = race_track_result_sprite_sources;
    allocation = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_SPRITE_4);
    if (allocation != 0) {
        object = allocation;
        palette_entries = palette.source;
        object->update_callback = D_80023FA8;
        register_node(object, draw_linked_sprites);

        primitive = object->sprite;
        negative = signed_position < 0;
        value = signed_position;
        position = object->position;
        if (negative) {
            value = -value;
            position->x.w.i = value;
        } else {
            position->x.w.i = value;
        }
        value = 0x80;
        aux_value = (u32)object->position;
        ((ObjectPosition *)aux_value)->y.w.i = value;

        aux_value = BLEND_ADD_QUARTER;
        primitive->tpage_abr = aux_value;
        primitive->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        value = settings->result_angle_z;
        allocation = NODE_BODY(object);
        effect = allocation;
        if (signed_position < 0) {
            value = -value;
        }
        primitive->angle_z = value;
        effect->scale_enabled = field_28_value;

        palette_value = settings->result_scale;
        tint_color = 0xC0C0C0;
        primitive->scale_x = primitive->scale_y = palette_value;
        source = palette_entries[palette_index];
        primitive->frame_index = 0;
        primitive->frame_ticks = 0;
        primitive->color.word = tint_color;
        primitive->source = source;
    }
}
