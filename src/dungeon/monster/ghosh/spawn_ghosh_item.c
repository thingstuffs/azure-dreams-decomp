#include "shared/item_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/ghosh.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "shared/direction.h"
#include "dungeon/level/movement_limits.h"



/* Spawns a medicinal herb 32 units above Ghosh with a velocity that follows Ghosh's facing. */
void spawn_ghosh_item(void)
{
    s32 direction_x;
    s32 world_x;
    s32 direction_y;
    ObjectNodeHeader *owner_node;
    ObjectPosition *source_pos;
    ActorRecord *owner_state;
    ConditionalSourceEffectBody *object_state;
    ObjectNodeHeader *spawned_object;
    SpriteFrameState *render_part;
    ObjectPosition *spawn_pos;
    SignedPair16 *direction_table;
    SignedPair16 *direction_entry;

    owner_node = ghosh_actor_node;
    source_pos = ghosh_actor_node->position;
    owner_state = NODE_BODY(owner_node);
    spawned_object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (spawned_object != 0) {
        spawned_object->update_callback = update_object_motion_and_landing;
        object_state = NODE_BODY(spawned_object);
        register_node(spawned_object, project_sprite_chain);
        render_part = spawned_object->sprite;
        render_part->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        object_state->owner = owner_state;
        spawn_pos = spawned_object->position;
        spawn_pos->x.w.i = source_pos->x.w.i;
        spawn_pos->y.w.i = source_pos->y.w.i;
        spawn_pos->z.w.i = source_pos->z.w.i - 0x20;
        direction_table = ghosh_effect_direction_offsets;
        direction_x = direction_table[FACING_DIRECTION(owner_state->creature.facing)].x;
        object_state->velocity_x = direction_x << 18;
        direction_y = direction_table[FACING_DIRECTION(owner_state->creature.facing)].y;
        object_state->velocity_z = -0x80000;
        object_state->acceleration_z = 0x14900;
        object_state->velocity_y = direction_y << 18;

        object_state->direction = FACING_DIRECTION(owner_state->creature.facing);
        render_part = spawned_object->sprite;
        render_part->scale_x = render_part->scale_y = ONE;
        direction_entry = &direction_table[FACING_DIRECTION(owner_state->creature.facing)];
        render_part->depth_bias = direction_entry->y * 6;
        owner_state->tail.scratch.ghosh.unk_AA = 0x4D;

        world_x = source_pos->x.w.i;
        object_state->tile_x = world_x / TILE_SIZE;
        object_state->tile_y = source_pos->y.w.i / TILE_SIZE;
        render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_part->source = &ghosh_dropped_item_sprite_source;
        object_state->item_subtype = ITEM_MEDICINAL_HERB_MAX_HP;
        object_state->item_kind = ITEM_KIND_HERB;
        object_state->item_amount = 0;
        object_state->item_flags = 0;
    }
}
