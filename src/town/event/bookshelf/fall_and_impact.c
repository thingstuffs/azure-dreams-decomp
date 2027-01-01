/* Accumulates an effect value and creates a pair of objects with offset positions. */
#include "town/event/bookshelf/fall_and_impact.h"
#include "town/person/effects.h"
#include "town/menu.h"
#include "town/menu/effect_callbacks_api.h"
#include "town/menu/object.h"
#include "shared/direction.h"
#include "town/scene/collision.h"

/* Tips the sprite about X, faster each call; on reaching a quarter turn it creates the paired effects. */
void update_effect_ramp_and_spawn_pair(TownObjectRecord *object, ObjectPosition *unused_object, IntVector3 *origin,
                                       SpriteFrameState *sprite) {
    object->work_90 += 4;
    sprite->angle_x += object->work_90;
    if (sprite->angle_x >= ANGLE_QUARTER_TURN) {
        sprite->angle_x = ANGLE_QUARTER_TURN;
    }
    if (sprite->angle_x == ANGLE_QUARTER_TURN) {
        create_paired_offset_effects(object, object, origin, sprite);
    }
}

/* Set the bounds and start an effect on each side. Vary the scale for nine ticks and reset X and Y on the tenth.
 * The caller passes its own record twice. */
void create_paired_offset_effects(TownObjectRecord *owner, TownObjectRecord *effect, IntVector3 *origin,
                                  SpriteFrameState *sprite) {
    ObjectPosition position;
    CollisionBounds *bounds;
    CollisionBounds *second_bounds;
    s32 y_component;
    s32 z_component;
    u32 offset_sum;
    ObjectNodeHeader *object;
    TownObjectRecord *object_body;
    ObjectPosition *first_y_data;
    ObjectPosition *first_z_data;
    ObjectPosition *second_y_data;

    effect->collider.head.bounds = &raised_effect_object_bounds;
    offset_sum = raised_effect_object_bounds.offset_y + raised_effect_object_bounds.size_y;
    position.x.v = origin->x + ((s32)(offset_sum + (offset_sum >> 31)) >> 1);
    bounds = effect->collider.head.bounds;
    position.y.v = origin->y + bounds->offset_y + bounds->size_y;
    position.z.v = origin->z;
    object = create_preset_sprite_object(&position);
    object->position->velocity_x.v = WORLD_UNITS(1);
    first_y_data = object->position;
    y_component = first_y_data->velocity_y.v;
    first_y_data->velocity_y.v = (y_component / 4);
    first_z_data = object->position;
    z_component = first_z_data->velocity_z.v;
    first_z_data->velocity_z.v = (z_component / 4);
    object_body = NODE_BODY(object);
    object_body->work_90 = 0;
    spawn_person_radial_effects(&position);
    second_bounds = effect->collider.head.bounds;
    position.x.v = origin->x - ((second_bounds->offset_y + second_bounds->size_y) / 3);
    object = create_preset_sprite_object(&position);
    object->position->velocity_x.v = WORLD_UNITS(-1) / 2;
    second_y_data = object->position;
    second_y_data->velocity_y.v /= 3;
    object_body = NODE_BODY(object);
    object_body->work_90 = 0;
    spawn_person_radial_effects(&position);
    owner->state_callback = update_three_axis_scale_effect;
    owner->timer = 10;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
}
