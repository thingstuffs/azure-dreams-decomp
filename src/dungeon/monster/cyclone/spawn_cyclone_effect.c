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
ObjectNodeHeader *create_cyclone_sprite_traveling_to_target(ActorRecord *owner, ObjectPosition *position, SpriteFrameState *sprite)
{
    SVECTOR offset;
    ObjectPosition *reference;
    ObjectNodeHeader * obj;
    ObjectPosition *coords;
    SpriteFrameState *child;
    CycloneBobbingMotionBody *part;
    s32 delta;

    reference = NODE_HEADER(owner->creature.target)->position;
    obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (obj != 0) {
        obj->update_callback = advance_cyclone_bobbing_effect;
        register_node(obj, project_sprite_chain);

        child = obj->sprite;
        child->animation_resource = sprite->animation_resource;
        child->scale_x = child->scale_y = ONE / 2;
        child->color.word = COLOR_NEUTRAL;
        child->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        child->tpage_abr |= BLEND_ADD;
        select_sprite_entry(child, 0x47, 0);

        coords = obj->position;
        part = NODE_BODY(obj);
        part->path = *position;

        offset.vx = offset.vy = offset.vz = 0;
        if (get_sprite_attachment_offset(sprite->source, sprite, &offset, 1) != 0) {
            part->path.x.w.i += offset.vx;
            coords->x.w.i = part->path.x.w.i;
            part->path.y.w.i += offset.vy;
            coords->y.w.i = part->path.y.w.i;
            part->path.z.w.i += offset.vz;
            coords->z.w.i = part->path.z.w.i;
        }

        part->path.velocity_x.v = (reference->x.v - part->path.x.v) / 32;
        part->path.velocity_y.v = (reference->y.v - part->path.y.v) / 32;
        delta = (reference->z.v -
                 (entity_height_offsets[owner->creature.target->creature.species] << 15) -
                 part->path.z.v) / 32;
        part->path.velocity_z.v = delta;
        return obj;
    }
    return 0;
}
