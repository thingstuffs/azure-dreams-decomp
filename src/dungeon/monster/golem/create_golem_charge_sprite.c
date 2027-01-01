#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "engine/node/allocation.h"
#include "engine/node.h"

#include "engine/scene.h"
/* Creates Golem's charge effect: a translucent sprite at the attachment of the current frame that follows Golem. */
ObjectNodeHeader *create_golem_charge_sprite(ActorRecord *owner, ObjectPosition *origin,
                                             SpriteFrameState *source_sprite) {
    SVECTOR offsets;
    ObjectNodeHeader *object;
    ObjectNodeHeader *owner_node;
    ObjectPosition *effect_position;
    SpriteFrameState *effect_sprite;
    CopiedRenderObjectBody *body;

    owner_node = NODE_HEADER(owner);
    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &owner_node->next);
    if (object != NULL) {
        object->update_callback = update_golem_charge_sprite;
        register_node(object, project_sprite_chain);

        body = NODE_BODY(object);
        body->owner_position = origin;
        body->owner_sprite = source_sprite;

        effect_sprite = object->sprite;
        effect_sprite->animation_resource = source_sprite->animation_resource;
        effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE;
        effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_sprite->tpage_abr |= BLEND_ADD;
        select_sprite_entry(effect_sprite, 0x38, 0);

        effect_position = object->position;
        *effect_position = *origin;
        offsets.vx = offsets.vy = offsets.vz = 0;
        if (get_sprite_attachment_offset(source_sprite->source, source_sprite,
                                         &offsets, GOLEM_EFFECT_ATTACHMENT) != NULL) {
            effect_position->x.w.i += offsets.vx;
            effect_position->y.w.i += offsets.vy;
            effect_position->z.w.i += offsets.vz;
        }
        return object;
    }
    return NULL;
}
