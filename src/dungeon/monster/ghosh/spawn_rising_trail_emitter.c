#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "dungeon/monster/ghosh.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "slus.h"
#include "sdk/rand.h"

/* Spawn and initialize an effect at a random offset from the source position. */
void spawn_rising_trail_emitter(void) {
    SpriteFrameState *sprite;
    ObjectPosition *effect_pos;
    ObjectPosition *selfi_position;
    ObjectNodeHeader *effect;
    GhoshTrailEmitterBody *effect_state;

    selfi_position = ghosh_boss_node->position;
    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->remaining_ticks = 30;
        effect_state->duration = 30;
        effect->update_callback = &update_rising_trail_emitter;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->depth_bias = 0;
        effect_pos = effect->position;
        effect_pos->x.v = selfi_position->x.v;
        effect_pos->y.v = selfi_position->y.v;
        effect_pos->z.v = selfi_position->z.v;
        effect_pos->x.w.i += (rand() & 0x3F) - 0x20;
        effect_pos->y.w.i += (rand() & 0x3F) - 0x20;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->flags |= SPRITE_HIDDEN;
        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
    }
}
