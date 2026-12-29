#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/monster/flame/strip_piece.h"
#include "sdk/libgte.h"




/* Creates a 16-segment cylindrical effect at the supplied position. */
void create_cylindrical_effect(ActorRecord *actor, ObjectPosition *origin, SpriteFrameState *unused_sprite)
{
    s16 segment;
    void (*callback)(RingSegmentBody *, ObjectPosition *, SpriteFrameState *);
    s32 blend_or_color;

    segment = 0;
    callback = fade_effect_and_spawn_textured_objects;
    blend_or_color = 32;
    for (; segment < RING_SEGMENT_COUNT; segment++) {
        ObjectNodeHeader *entity;
        RingSegmentBody *body;
        ObjectPosition *position;
        SpriteFrameState *sprite;
        s32 angle;
        s32 next_angle;
        s16 radial_offset;
        ObjectNodeHeader *init_entity;
        s32 lifetime;
        s32 trig_value;

        entity = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (entity == 0) {
            continue;
        }

        body = NODE_BODY(entity);
        lifetime = 50;
        init_entity = entity;
        body->remaining_ticks = lifetime;
        body->source_action_timer = actor->action_timer;
        entity->update_callback = callback;
        register_node(init_entity, project_sprite_chain);

        sprite = entity->sprite;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr = blend_or_color;
        sprite->flags |= SPRITE_HIDDEN;

        position = entity->position;
        position->x.v = origin->x.v;
        next_angle = (segment + 1) << 8;
        position->y.v = origin->y.v;
        position->z.v = origin->z.v;

        body->vertices[1][STRIP_COORD_Z] = -64;
        body->vertices[0][STRIP_COORD_Z] = -64;
        body->vertices[3][STRIP_COORD_Z] = 0;
        body->vertices[2][STRIP_COORD_Z] = 0;

        trig_value = rcos(next_angle);
        angle = segment << 8;
        radial_offset = (trig_value * 24) >> 12;
        body->vertices[2][STRIP_COORD_X] = radial_offset;
        body->vertices[0][STRIP_COORD_X] = radial_offset;

        trig_value = rcos(angle);
        radial_offset = (trig_value * 24) >> 12;
        body->vertices[3][STRIP_COORD_X] = radial_offset;
        body->vertices[1][STRIP_COORD_X] = radial_offset;

        trig_value = rsin(next_angle);
        radial_offset = (trig_value * 24) >> 12;
        body->vertices[2][STRIP_COORD_Y] = radial_offset;
        body->vertices[0][STRIP_COORD_Y] = radial_offset;

        trig_value = rsin(angle);
        radial_offset = (trig_value * 24) >> 12;
        body->vertices[3][STRIP_COORD_Y] = radial_offset;
        body->vertices[1][STRIP_COORD_Y] = radial_offset;

        sprite = entity->sprite;
        sprite->color.c.r = blend_or_color;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
        sprite->color.c.b = blend_or_color;
        body->red = sprite->color.c.r;
        body->green = sprite->color.c.g;
        body->blue = sprite->color.c.b;
    }
}
