#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/data.h"
#include "engine/scene.h"

#include "engine/node/allocation.h"
#include "engine/node/registration.h"

/* Creates an attached sprite object with copied appearance and an optional position offset. */
void create_attached_sprite_with_offset(ActorRecord *owner_data, ObjectPosition *base_position, SpriteFrameState *sprite_template, s16 offset_id) {
    u16 sprite_height;
    SpriteFrameState *owner_model;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    AttachedSpriteWithOffsetBody *object_data;
    ObjectNodeHeader *object;

    object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (object != NULL) {
        object_data = NODE_BODY(object);
        object->update_callback = beldo_object_callback;
        object_data->offset_id = offset_id;
        object_data->owner = NODE_HEADER(owner_data);
        object_data->sprite_direction = owner_data->creature.facing;
        object_data->facing = owner_data->creature.facing;
        sprite = object->sprite;
        *sprite = *sprite_template;
        register_node(object, project_sprite_chain);
        sprite->frameTable = beldo_glow_direction_frames;
        select_sprite_entry(sprite, *(beldo_glow_direction_frames + VIEW_DIRECTION(owner_data->creature.facing)), 0);
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_HIDDEN;
        position = object->position;
        position->x.w.i = base_position->x.w.i;
        position->y.w.i = base_position->y.w.i;
        position->z.w.i = base_position->z.w.i;
        owner_model = NODE_HEADER(owner_data)->sprite;
        if (get_sprite_attachment_offset(owner_model->source, owner_model, (SVECTOR *)&object_data->previous_offset_x, offset_id) != 0) {
            position->x.w.i = position->x.w.i + object_data->previous_offset_x;
            position->y.w.i = position->y.w.i + object_data->previous_offset_y;
            position->z.w.i = position->z.w.i + object_data->previous_offset_z;
        }
        sprite->scale_x = sprite_template->scale_x;
        sprite_height = sprite_template->scale_y;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->scale_y = sprite_height;
    }
}
