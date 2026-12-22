#include "slus/data.h"
#include "shared/object_node.h"
#include "dungeon/monster/barong.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/data.h"

/* Creates a dungeon entity with the supplied position, direction, and object data. */
void create_randomized_item_object(ActorRecord *owner, ObjectPosition *source_pos, SpriteFrameState *unused,
                   ActorRecord *object)
{
    ObjectNodeHeader *entity;
    TossedItemMotionBody *work;
    SpriteFrameState *render;
    ObjectPosition *position;
    ItemCategory *item_category_table;
    ItemCategory *item_category;
    s32 *results;
    s32 word_index;
    s16 *icon_words;

    entity = allocate_flagged_object_node(0x12);
    if (entity == 0) {
        return;
    }

    entity->update_callback = update_tossed_item_motion;
    register_node(entity, project_sprite_chain);

    render = entity->sprite;
    render->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
    work = NODE_BODY(entity);
    work->owner = owner;
    work->item = object->carried_item;
    select_random_replacement_item(&work->item, object);
    object->carried_item.subtype = 0;
    object->carried_item.kind = 0;

    position = entity->position;
    position->x.w.i = source_pos->x.w.i;
    position->y.w.i = source_pos->y.w.i;
    position->z.w.i = source_pos->z.w.i - 0x20;

    work->velocity_x = barong_direction_vectors[(object->facing >> 9) & 7].x << 18;
    work->velocity_y = barong_direction_vectors[(object->facing >> 9) & 7].y << 18;
    work->velocity_z = 0xFFF80000;
    work->acceleration_z = 0x14900;
    work->direction = (object->facing >> 9) & 7;

    render = entity->sprite;
    render->scale_y = 0x1000;
    render->scale_x = 0x1000;
    render->depth_bias = barong_direction_vectors[(object->facing >> 9) & 7].y * 6;

    owner->unk_A0.parts.high = 0x4D;
    work->cell_x = (s16)source_pos->x.w.i / 0x40;
    work->cell_y = (s16)source_pos->y.w.i / 0x40;

    results = item_display_icon_words;
    item_category_table = item_category_groups;
    render->color.c.b = 0x80;
    render->color.c.g = 0x80;
    render->color.c.r = 0x80;

    item_category = &item_category_table[work->item.kind];
    /* The icon is the second halfword in both the five-word and three-word formats. */
    if (item_category->record_format == 0) {
        word_index = work->item.subtype * 5;
    } else {
        word_index = work->item.subtype * 3;
    }
    icon_words = item_category->records;
    render->source = results[icon_words[word_index * 2 + 1]];
}
