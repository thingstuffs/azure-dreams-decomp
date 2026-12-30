#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/graphics.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/monster/cyclone/bobbing_motion.h"

/*
 * Creates a bobbing effect sprite at the source, moved by its attachment offset, with a velocity of one 32nd of the
 * distance to a point half a species height above the target.
 */
ObjectNodeHeader *create_cyclone_sprite_traveling_to_target(ActorRecord *owner, ObjectPosition *position,
                                                            SpriteFrameState *sprite) {
    SVECTOR offset;
    ObjectPosition *target_position;
    ObjectNodeHeader *obj;
    ObjectPosition *coords;
    SpriteFrameState *child;
    CycloneBobbingMotionBody *motion;
    s32 velocity_z;

    target_position = NODE_HEADER(owner->creature.target)->position;
    obj = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = update_cyclone_bobbing_effect;
        register_node(obj, project_sprite_chain);

        child = obj->sprite;
        child->animation_resource = sprite->animation_resource;
        child->scale_x = child->scale_y = ONE / 2;
        child->color.word = COLOR_NEUTRAL;
        child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        child->tpage_abr |= BLEND_ADD;
        select_sprite_entry(child, 0x47, 0);

        coords = obj->position;
        motion = NODE_BODY(obj);
        motion->path = *position;

        offset.vx = offset.vy = offset.vz = 0;
        if (get_sprite_attachment_offset(sprite->source, sprite, &offset, 1) != NULL) {
            motion->path.x.w.i += offset.vx;
            coords->x.w.i = motion->path.x.w.i;
            motion->path.y.w.i += offset.vy;
            coords->y.w.i = motion->path.y.w.i;
            motion->path.z.w.i += offset.vz;
            coords->z.w.i = motion->path.z.w.i;
        }

        motion->path.velocity_x.v = (target_position->x.v - motion->path.x.v) / 32;
        motion->path.velocity_y.v = (target_position->y.v - motion->path.y.v) / 32;
        velocity_z = (target_position->z.v - (entity_height_offsets[owner->creature.target->creature.species] << 15) -
                      motion->path.z.v) /
                     32;
        motion->path.velocity_z.v = velocity_z;
        return obj;
    }
    return NULL;
}
