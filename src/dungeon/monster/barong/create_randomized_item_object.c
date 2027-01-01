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
#include "shared/item_ids.h"

/* Toss an item forward from 32 units above Barong and clear the carried slot.
 * If no replacement qualifies, toss the original item. If allocation fails, keep it. */
void create_randomized_item_object(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *unused_sprite,
                                   ActorRecord *actor) {
    ObjectNodeHeader *entity;
    TossedItemMotionBody *motion;
    SpriteFrameState *render;
    ObjectPosition *position;
    ItemCategory *item_category_table;
    ItemCategory *item_category;
    SpritePartCommand **icon_sources;

    entity = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (entity == NULL) {
        return;
    }

    entity->update_callback = update_tossed_item_motion;
    register_node(entity, project_sprite_chain);

    render = entity->sprite;
    render->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
    motion = NODE_BODY(entity);
    motion->owner = body;
    motion->item = actor->creature.carried_item;
    select_random_replacement_item(&motion->item, actor);
    actor->creature.carried_item.subtype = 0;
    actor->creature.carried_item.kind = ITEM_KIND_NONE;

    position = entity->position;
    position->x.w.i = source_pos->x.w.i;
    position->y.w.i = source_pos->y.w.i;
    position->z.w.i = source_pos->z.w.i - 32;

    motion->velocity_x = barong_direction_vectors[FACING_DIRECTION(actor->creature.facing)].x << 18;
    motion->velocity_y = barong_direction_vectors[FACING_DIRECTION(actor->creature.facing)].y << 18;
    motion->velocity_z = -0x80000;
    motion->acceleration_z = 0x14900;
    motion->direction = FACING_DIRECTION(actor->creature.facing);

    render = entity->sprite;
    render->scale_x = render->scale_y = ONE;
    render->depth_bias = barong_direction_vectors[FACING_DIRECTION(actor->creature.facing)].y * 6;

    body->action_work.parts.high = 0x4D;
    motion->cell_x = source_pos->x.w.i / TILE_SIZE;
    motion->cell_y = source_pos->y.w.i / TILE_SIZE;

    icon_sources = display_icon_commands;
    item_category_table = item_category_groups;
    render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;

    item_category = &item_category_table[motion->item.kind];
    render->source = icon_sources[item_category->record_format == 0
                                      ? item_category->records.full[motion->item.subtype].icon_index
                                      : item_category->records.brief[motion->item.subtype].icon_index];
}
