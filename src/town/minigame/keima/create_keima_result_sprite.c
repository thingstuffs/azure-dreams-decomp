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

/* Create a race result sprite from source_index at the absolute value of signed_position. Negate the rotation angle
 * for negative input. */
void create_keima_result_sprite(s32 signed_position, s32 source_index, KeimaState *settings, s32 scale_enabled)
{
    KeimaResultSpriteSources result_sources = race_track_result_sprite_sources;
    s32 angle;
    ObjectNodeHeader *object;
    EffectScaleState *effect;
    SpriteFrameState *sprite;

    object = allocate_flagged_object_node(NODE_WITH_PLAIN_SPRITE | NODE_SPRITE_4);
    if (object != 0) {
        object->update_callback = D_80023FA8;
        effect = NODE_BODY(object);
        register_node(object, draw_linked_sprites);

        sprite = object->sprite;
        object->position->x.w.i = abs(signed_position);
        object->position->y.w.i = 0x80;

        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        angle = settings->result_angle_z;
        if (signed_position < 0) {
            angle = -angle;
        }
        sprite->angle_z = angle;
        effect->scale_enabled = scale_enabled;

        sprite->scale_x = sprite->scale_y = settings->result_scale;
        sprite->source = result_sources.source[source_index];
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = COLOR_BRIGHT_GRAY;
    }
}
