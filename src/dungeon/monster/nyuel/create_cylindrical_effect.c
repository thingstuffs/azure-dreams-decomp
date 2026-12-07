#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/nyuel.h"
#include "sdk/libgte.h"




/* Creates a 16-segment cylindrical effect at the supplied position. */
void create_cylindrical_effect(ActorRecord *source, ObjectPosition *origin)
{
    s16 segment;
    void (*callback)(NyuelEffectBody *, ObjectPosition *, SpriteFrameState *);
    s32 base_color;

    segment = 0;
    callback = fade_effect_and_spawn_textured_objects;
    base_color = 32;
    for (; segment < 16; segment++) {
        NyuelEffectNode *entity;
        NyuelEffectBody *sub;
        ObjectPosition *position;
        SpriteFrameState *prim;
        s32 angle;
        s32 next_angle;
        s16 radial_offset;
        NyuelEffectNode *init_entity;
        s32 lifetime;
        s32 unit_scale;
        u8 color_copy;
        s32 trig_angle;
        s32 trig_value;

        entity = (NyuelEffectNode *)allocate_flagged_object_node(18);
        if (entity == 0) {
            continue;
        }

        sub = &entity->body;
        lifetime = 50;
        init_entity = entity;
        sub->lifetime = lifetime;
        sub->timer = source->action_timer;
        entity->header.update_callback = callback;
        register_node(&init_entity->header, project_sprite_chain);

        prim = entity->header.sprite;
        prim->flags |= 0xC;
        prim->tpage_abr = base_color;
        prim->flags |= 0x80;

        position = entity->header.position;
        position->x.v = origin->x.v;
        next_angle = (segment + 1) << 8;
        position->y.v = origin->y.v;
        position->z.v = origin->z.v;

        sub->corners[1][2] = -64;
        sub->corners[0][2] = -64;
        sub->corners[3][2] = 0;
        sub->corners[2][2] = 0;

        trig_value = rcos(next_angle);
        angle = segment << 8;
        trig_angle = angle;
        radial_offset = (trig_value * 24) >> 12;
        sub->corners[2][0] = radial_offset;
        sub->corners[0][0] = radial_offset;

        trig_value = rcos(trig_angle);
        trig_angle = next_angle;
        radial_offset = (trig_value * 24) >> 12;
        sub->corners[3][0] = radial_offset;
        sub->corners[1][0] = radial_offset;

        trig_value = rsin(trig_angle);
        trig_angle = angle;
        radial_offset = (trig_value * 24) >> 12;
        sub->corners[2][1] = radial_offset;
        sub->corners[0][1] = radial_offset;

        trig_value = rsin(trig_angle);
        radial_offset = (trig_value * 24) >> 12;
        sub->corners[3][1] = radial_offset;
        sub->corners[1][1] = radial_offset;

        prim = entity->header.sprite;
        prim->color.c.r = base_color;
        color_copy = base_color;
        unit_scale = 4096;
        prim->scale_y = unit_scale;
        prim->scale_x = unit_scale;
        prim->color.c.g = 128;
        prim->color.c.b = base_color;
        sub->red = prim->color.c.r;
        sub->green = prim->color.c.g;
        sub->blue = prim->color.c.b;
    }
}
