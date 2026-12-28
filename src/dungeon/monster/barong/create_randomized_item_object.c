#include "slus/data.h"
#include "shared/object_node.h"
#include "dungeon/monster/barong.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/data.h"
#include "dungeon/level/movement_limits.h"

/* Tosses a random replacement for the item that Barong carries along its facing, from 32 units above it; Barong no
 * longer carries an item. */
void create_randomized_item_object(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *unused_sprite,
                   ActorRecord *actor)
{
    ObjectNodeHeader *entity;
    TossedItemMotionBody *work;
    SpriteFrameState *render;
    ObjectPosition *position;
    ItemCategory *item_category_table;
    ItemCategory *item_category;
    SpritePartCommand **results;

    entity = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (entity == 0) {
        return;
    }

    entity->update_callback = update_tossed_item_motion;
    register_node(entity, project_sprite_chain);

    render = entity->sprite;
    render->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
    work = NODE_BODY(entity);
    work->owner = body;
    work->item = actor->creature.carried_item;
    select_random_replacement_item(&work->item, actor);
    actor->creature.carried_item.subtype = 0;
    actor->creature.carried_item.kind = 0;

    position = entity->position;
    position->x.w.i = source_pos->x.w.i;
    position->y.w.i = source_pos->y.w.i;
    position->z.w.i = source_pos->z.w.i - 0x20;

    work->velocity_x = barong_direction_vectors[FACING_DIRECTION(actor->creature.facing)].x << 18;
    work->velocity_y = barong_direction_vectors[FACING_DIRECTION(actor->creature.facing)].y << 18;
    work->velocity_z = -0x80000;
    work->acceleration_z = 0x14900;
    work->direction = FACING_DIRECTION(actor->creature.facing);

    render = entity->sprite;
    render->scale_x = render->scale_y = ONE;
    render->depth_bias = barong_direction_vectors[FACING_DIRECTION(actor->creature.facing)].y * 6;

    body->action_work.parts.high = 0x4D;
    work->cell_x = source_pos->x.w.i / TILE_SIZE;
    work->cell_y = source_pos->y.w.i / TILE_SIZE;

    results = display_icon_commands;
    item_category_table = item_category_groups;
    render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;

    item_category = &item_category_table[work->item.kind];
    render->source = results[item_category->record_format == 0
        ? item_category->records.full[work->item.subtype].icon_index
        : item_category->records.brief[work->item.subtype].icon_index];
}
