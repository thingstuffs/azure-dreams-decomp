#include "shared/entity.h"
#include "engine/node/registration.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/position_views.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "sdk/abs.h"
#include "town/minigame/keima.h"
#include "town/person.h"
#include "town/system.h"

/* Creates a race result sprite at X = the magnitude of signed_position, turned the other way for a negative value;
 * palette_index picks its source. */
void create_keima_result_sprite(s32 signed_position, s32 source_index, KeimaState *settings, s32 scale_enabled)
{
    KeimaResultSpriteSources result_sources = race_track_result_sprite_sources;
    s32 angle;
    ObjectNodeHeader *object;
    EffectScaleState *effect;
    SpriteFrameState *primitive;

    object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_SPRITE_4);
    if (object != 0) {
        object->update_callback = D_80023FA8;
        effect = NODE_BODY(object);
        register_node(object, draw_linked_sprites);

        primitive = object->sprite;
        object->position->x.w.i = abs(signed_position);
        object->position->y.w.i = 0x80;

        primitive->tpage_abr = BLEND_ADD_QUARTER;
        primitive->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        angle = settings->result_angle_z;
        if (signed_position < 0) {
            angle = -angle;
        }
        primitive->angle_z = angle;
        effect->scale_enabled = scale_enabled;

        primitive->scale_x = primitive->scale_y = settings->result_scale;
        primitive->source = result_sources.source[source_index];
        primitive->frame_index = 0;
        primitive->frame_ticks = 0;
        primitive->color.word = 0xC0C0C0;
    }
}
