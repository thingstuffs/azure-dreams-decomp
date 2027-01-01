#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/monster/golem.h"

#include "dungeon/data.h"

/* Creates an additive effect sprite at the actor's position plus its sprite's attachment offset. Returns the node, or
 * 0 if none. */
struct ObjectNodeHeader *create_actor_animation_effect(ActorRecord *unused_actor, ObjectPosition *position,
                                                       SpriteFrameState *sprite) {
    SVECTOR offsets;
    ObjectNodeHeader *object;
    ObjectPosition *effect_position;
    SpriteFrameState *effect_sprite;

    object = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = golem_object_callback;
        register_node(object, project_sprite_chain);

        effect_sprite = object->sprite;
        effect_sprite->animation_resource = sprite->animation_resource;
        effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->depth_bias = 1;
        effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_sprite->tpage_abr |= BLEND_ADD;
        select_sprite_entry(effect_sprite, 0x37, 0);

        effect_position = object->position;
        *effect_position = *position;

        offsets.vx = offsets.vy = offsets.vz = 0;
        if (get_sprite_attachment_offset(sprite->source, sprite, &offsets, GOLEM_EFFECT_ATTACHMENT) != NULL) {
            effect_position->x.w.i += offsets.vx;
            effect_position->y.w.i += offsets.vy;
            effect_position->z.w.i += offsets.vz;
        }
        return object;
    }
    return NULL;
}
