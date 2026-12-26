/* Accumulates an effect value and creates a pair of objects with offset positions. */
#include "town/menu/paired_offset_effects_g00579.h"
#include "town/person/effects.h"
#include "town/menu.h"
#include "town/menu/effect_callbacks_api.h"
#include "town/menu/object.h"
#include "shared/direction.h"
#include "town/scene/collision.h"

/* Increases the step by four, adds it to a capped value, and creates paired effects when it reaches 0x400. */
void advance_effect_ramp_and_spawn_pair(TownObjectRecord *object, ObjectPosition *position, IntVector3 *origin, SpriteFrameState *sprite) {
    object->unk_90 += 4;
    sprite->angle_x += object->unk_90;
    if (sprite->angle_x >= ANGLE_QUARTER_TURN) {
        sprite->angle_x = ANGLE_QUARTER_TURN;
    }
    if (sprite->angle_x == ANGLE_QUARTER_TURN) {
        create_paired_offset_effects(object, object, origin, sprite);
    }
}

/* Gives the object its bounds, starts one effect on each side of it and lets the object swell for ten ticks. The caller passes
 * its own record twice. */
void create_paired_offset_effects(TownObjectRecord *owner, TownObjectRecord *effect, IntVector3 *origin, SpriteFrameState *sprite) {
    ObjectPosition position;
    CollisionBounds *bounds;
    CollisionBounds *second_bounds;
    s32 y_component;
    s32 z_component;
    u32 offset_sum;
    ObjectNodeHeader *first_object;
    TownObjectRecord *object_body;
    ObjectPosition *first_y_data;
    ObjectPosition *first_z_data;
    ObjectPosition *second_y_data;

    effect->collider.head.bounds = &raised_effect_object_bounds;
    offset_sum = raised_effect_object_bounds.offset_y + raised_effect_object_bounds.size_y;
    position.x.v = origin->x + ((s32) (offset_sum + (offset_sum >> 0x1F)) >> 1);
    bounds = effect->collider.head.bounds;
    position.y.v = origin->y + bounds->offset_y + bounds->size_y;
    position.z.v = origin->z;
    first_object = create_preset_sprite_object(&position);
    first_object->position->velocity_x.v = WORLD_UNITS(1);
    first_y_data = first_object->position;
    y_component = first_y_data->velocity_y.v;
    first_y_data->velocity_y.v = (y_component / 4);
    first_z_data = first_object->position;
    z_component = first_z_data->velocity_z.v;
    first_z_data->velocity_z.v = (z_component / 4);
    object_body = NODE_BODY(first_object);
    object_body->unk_90 = 0;
    spawn_person_radial_effects(&position);
    second_bounds = effect->collider.head.bounds;
    position.x.v = origin->x - ((second_bounds->offset_y
        + second_bounds->size_y) / 3);
    first_object = create_preset_sprite_object(&position);
    first_object->position->velocity_x.v = WORLD_UNITS(-1) / 2;
    second_y_data = first_object->position;
    second_y_data->velocity_y.v = (second_y_data->velocity_y.v / 3);
    object_body = NODE_BODY(first_object);
    object_body->unk_90 = 0;
    spawn_person_radial_effects(&position);
    owner->state_callback = update_three_axis_scale_effect;
    owner->timer = 0xA;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
}
