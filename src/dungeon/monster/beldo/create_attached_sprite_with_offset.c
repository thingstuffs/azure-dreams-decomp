#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/data.h"
#include "engine/scene.h"

/* The sprite copy advances four words at a time. Both end pointers reach register_node. */
typedef struct {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
} SpriteCopyChunk;

extern ObjectNodeHeader *allocate_list_node(s32, ObjectNodeHeader **);
extern s32 register_node();

/* Creates an attached sprite object with copied appearance and an optional position offset. */
void create_attached_sprite_with_offset(ActorRecord *owner_data, ObjectPosition *base_position, SpriteFrameState *sprite_template, s16 offset_id) {
    u32 sprite_flags;
    u16 sprite_height;
    s16 saved_offset_id;
    SpriteFrameState *owner_model;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    AttachedSpriteWithOffsetBody *object_data;
    ObjectNodeHeader *object;
    SpriteCopyChunk *copy_dst;
    SpriteCopyChunk *copy_src;

    saved_offset_id = offset_id;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != NULL) {
        object_data = NODE_BODY(object);
        object->update_callback = beldo_object_callback;
        object_data->offset_id = offset_id;
        object_data->owner = NODE_HEADER(owner_data);
        object_data->unk_94 = owner_data->facing;
        copy_src = (SpriteCopyChunk *)sprite_template;
        object_data->facing = owner_data->facing;
        sprite = object->sprite;
        copy_dst = (SpriteCopyChunk *)sprite;
        do {
            *copy_dst = *copy_src;
            copy_src++;
            copy_dst++;
        } while (copy_src != (SpriteCopyChunk *)(sprite_template + 1));
        register_node(object, project_sprite_chain, copy_dst, copy_src);
        sprite->frameTable = beldo_frame_set_3;
        select_sprite_entry(sprite, *(beldo_frame_set_3 + ((((s32) (g_game_work.view.camera_rotation.parts.viewAngle
            + owner_data->facing + 0x100) >> 9) & 7))), 0);
        sprite_flags = sprite->flags | 0xC;
        sprite->flags = sprite_flags;
        sprite->tpage_abr = 0x20;
        sprite->flags |= 0x80;
        position = object->position;
        position->x.w.i = base_position->x.w.i;
        position->y.w.i = base_position->y.w.i;
        position->z.w.i = base_position->z.w.i;
        owner_model = NODE_HEADER(owner_data)->sprite;
        if (resolve_record_orientation_or_fallback(owner_model->source, owner_model, (SVECTOR *)&object_data->previous_offset_x, saved_offset_id) != 0) {
            position->x.w.i = position->x.w.i + object_data->previous_offset_x;
            position->y.w.i = position->y.w.i + object_data->previous_offset_y;
            position->z.w.i = position->z.w.i + object_data->previous_offset_z;
        }
        sprite->scale_x = (u16) sprite_template->scale_x;
        sprite_height = (u16) sprite_template->scale_y;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        sprite->scale_y = sprite_height;
    }
}
