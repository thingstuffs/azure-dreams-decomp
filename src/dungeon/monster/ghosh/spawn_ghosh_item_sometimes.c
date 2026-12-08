#include "shared/object_node.h"
#include "shared/game_state.h"
#include "dungeon/monster/ghosh.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"
#include "engine/node.h"
#include "sdk/libc.h"

extern M2C_UNK ghosh_conditional_item_sprite_source;


/* Spawn and initialize an effect at the source position when its mode and status allow it. */
void spawn_ghosh_item_sometimes(void) {
    s32 rounded_x;
    s32 rounded_y;
    u8 high_byte;
    u8 low_byte;
    u16 count;
    register SpriteFrameState *sprite;
    ConditionalSourceEffectBody *effect_state;
    ObjectPosition *source_pos;
    ActorRecord *source_state;
    ConditionalSourceEffectNode *effect;
    ObjectPosition *effect_pos;
    void *source;

    source = ghosh_actor_node;
    {
        low_byte = GAME_STATE->ghosh_counter_low;
        high_byte = GAME_STATE->ghosh_counter_high;
    }
    count = low_byte | (high_byte << 8);
    source_pos = ghosh_actor_node->position;
    source_state = NODE_BODY(source);
    if (((count & 3) == 1) && !(rand() & 1)) {
        effect = (ConditionalSourceEffectNode *)allocate_flagged_object_node(0x12);
        if (effect != NULL) {
            effect_state = &effect->body;
            effect_state->phase = 3;
            effect->header.update_callback = update_object_motion_and_landing;
            register_node(&effect->header, project_sprite_chain);
            sprite = effect->header.sprite;
            sprite->flags = (u16) (sprite->flags & 0xFFF3);
            effect_state->owner = source_state;
            effect_pos = effect->header.position;
            effect_pos->x.w.i = (u16) source_pos->x.w.i;
            effect_pos->y.w.i = (u16) source_pos->y.w.i;
            effect_pos->z.w.i = (s16) (source_pos->z.w.i - 0x80);
            effect_state->velocity_y = 0;
            effect_state->velocity_x = 0;
            effect_state->velocity_z = 0;
            effect_state->acceleration_z = 0;
            effect_state->direction = (s16) ((source_state->facing >> 9) & 7);
            sprite = effect->header.sprite;
            sprite->scale_y = 0x1000;
            sprite->scale_x = 0x1000;
            sprite->depth_bias = (s16) (ghosh_effect_direction_offsets[(source_state->facing >> 9) & 7].y * 6);
            source_state->unk_AA = 0x4D;
            rounded_x = source_pos->x.w.i;
            effect_state->tile_x = (s8) (rounded_x / 64);
            rounded_y = source_pos->y.w.i;
            effect_state->tile_y = (s8) (rounded_y / 64);
            sprite->color.c.b = 0x80;
            sprite->color.c.g = 0x80;
            sprite->color.c.r = 0x80;
            sprite->source = &ghosh_conditional_item_sprite_source;
            sprite->flags = (u16) (sprite->flags | 0x80);
            effect_state->item_subtype = 3;
            effect_state->item_kind = 6;
            effect_state->item_amount = 0;
            effect_state->item_flags = 0;
        }
    }
}
