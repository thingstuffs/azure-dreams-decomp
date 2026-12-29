#include "shared/object_node.h"
#include "slus.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/trail_emitter.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/system.h"
#include "engine/node.h"

struct Dst;
struct Elem;


/* Create an effect at the source position and play its sound. */
void spawn_cascading_trail_emitter(void) {
    SpriteFrameState *sprite;
    int (*draw_callback)(void *, ObjectPosition *, SpriteFrameState *);
    ObjectPosition *source_pos;
    ObjectNodeHeader *effect;
    GhoshTrailEmitterBody *effect_params;
    ObjectPosition *effect_pos;

    source_pos = ghosh_boss_node->position;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        draw_callback = project_sprite_chain;
        effect_params = NODE_BODY(effect);
        effect_params->remaining_ticks = 0x1E;
        effect_params->duration = 0x1E;
        effect->update_callback = &update_cascading_trail_emitter;
        register_node(effect, draw_callback);
        sprite = effect->sprite;
        sprite->depth_bias = 0;
        effect_pos = effect->position;
        effect_pos->x.v = source_pos->x.v;
        effect_pos->y.v = source_pos->y.v;
        effect_pos->z.v = source_pos->z.v;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->flags |= SPRITE_HIDDEN;
        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
        play_sound_if_enabled(AUDIO_SPELL_CAST);
    }
}
