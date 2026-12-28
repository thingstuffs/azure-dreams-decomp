#include "shared/item_ids.h"
#include "shared/object_node.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/game_state.h"
#include "dungeon/monster/ghosh.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "shared/direction.h"
#include "dungeon/level/movement_limits.h"



/* When Ghosh's counter is 1 modulo 4, spawns a hidden Wind Crystal 128 units above Ghosh in half of the calls. */
void spawn_ghosh_item_sometimes(void) {
    s32 rounded_x;
    s32 rounded_y;
    u8 high_byte;
    u8 low_byte;
    u16 count;
    SpriteFrameState *sprite;
    ConditionalSourceEffectBody *effect_state;
    ObjectPosition *source_pos;
    ActorRecord *source_state;
    ObjectNodeHeader *effect;
    ObjectPosition *effect_pos;
    void *source;

    source = ghosh_actor_node;
    low_byte = GAME_STATE->ghosh_counter_low;
    high_byte = GAME_STATE->ghosh_counter_high;
    count = low_byte | (high_byte << 8);
    source_pos = ghosh_actor_node->position;
    source_state = NODE_BODY(source);
    if (((count & 3) == 1) && !(rand() & 1)) {
        effect = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (effect != NULL) {
            effect_state = NODE_BODY(effect);
            effect_state->phase = GHOSH_ITEM_WAIT;
            effect->update_callback = update_object_motion_and_landing;
            register_node(effect, project_sprite_chain);
            sprite = effect->sprite;
            sprite->flags = sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            effect_state->owner = source_state;
            effect_pos = effect->position;
            effect_pos->x.w.i = source_pos->x.w.i;
            effect_pos->y.w.i = source_pos->y.w.i;
            effect_pos->z.w.i = source_pos->z.w.i - 0x80;
            effect_state->velocity_y = 0;
            effect_state->velocity_x = 0;
            effect_state->velocity_z = 0;
            effect_state->acceleration_z = 0;
            effect_state->direction = FACING_DIRECTION(source_state->creature.facing);
            sprite = effect->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->depth_bias = ghosh_effect_direction_offsets[FACING_DIRECTION(source_state->creature.facing)].y * 6;
            source_state->tail.scratch.ghosh.unk_AA = 0x4D;
            rounded_x = source_pos->x.w.i;
            effect_state->tile_x = rounded_x / TILE_SIZE;
            rounded_y = source_pos->y.w.i;
            effect_state->tile_y = rounded_y / TILE_SIZE;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->source = ghosh_conditional_item_sprite_source;
            sprite->flags |= SPRITE_HIDDEN;
            effect_state->item_subtype = ITEM_WIND_CRYSTAL;
            effect_state->item_kind = ITEM_KIND_CRYSTAL;
            effect_state->item_amount = 0;
            effect_state->item_flags = 0;
        }
    }
}
