#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/golem.h"

#include "engine/scene.h"
#include "dungeon/data.h"

/* Creates a double-size glowing effect by the given sprite and returns its node, or 0 if none could be made. */
struct ObjectNodeHeader *create_large_animation_effect(ActorRecord *unused_actor, ObjectPosition *position,
                                                       SpriteFrameState *source_sprite) {
    SVECTOR offsets;
    ObjectNodeHeader *obj;
    ObjectPosition *effect_position;
    SpriteFrameState *effect_sprite;

    obj = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = golem_object_callback;
        register_node(obj, project_sprite_chain);

        effect_sprite = obj->sprite;
        effect_sprite->animation_resource = source_sprite->animation_resource;
        effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE * 2;
        effect_sprite->depth_bias = 1;
        effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_sprite->tpage_abr |= BLEND_ADD;
        select_sprite_entry(effect_sprite, 0x39, 0);

        effect_position = obj->position;
        *effect_position = *position;
        offsets.vx = offsets.vy = offsets.vz = 0;
        if (get_sprite_attachment_offset(source_sprite->source, source_sprite,
                                         &offsets, GOLEM_EFFECT_ATTACHMENT) != NULL) {
            effect_position->x.w.i += offsets.vx;
            effect_position->y.w.i += offsets.vy;
            effect_position->z.w.i += offsets.vz;
        }
        return obj;
    }
    return NULL;
}
