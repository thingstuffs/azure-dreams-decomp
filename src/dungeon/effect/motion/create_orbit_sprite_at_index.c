#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libgte.h"
#include "engine/node.h"
#include "slus.h"

#include "dungeon/effect/sprite/high_particle_entries.h"

/* Creates an effect at the origin with index-dependent color, scale, and position. */
void * create_orbit_sprite_at_index(ObjectPosition *origin, s16 index) {
    u8 color_index;
    s32 frame;
    s16 scale;
    s8 shade;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    IndexedColorSpriteBody *state;
    ObjectNodeHeader *effect;

    color_index = index;
    effect = allocate_flagged_object_node(0x212);
    if (effect != NULL) {
        effect->update_callback = advance_orbit_and_position;
        state = NODE_BODY(effect);
        state->center_x = origin->x.w.i;
        state->center_y = origin->y.w.i;
        frame = index;
        state->center_z = origin->z.w.i;
        state->orbit_angle = (s16) ((frame << 8) % 0x1000);
        sprite = effect->sprite;
        color_index <<= 3;
        shade = ~color_index;
        sprite->color.c.b = shade;
        sprite->color.c.g = shade;
        sprite->color.c.r = shade;
        select_record_entry_and_value(sprite, high_particle_sprite_entries, (s16) (7 - frame % 8));
        scale = (frame << 6) + 0x1000;
        sprite->scale_y = scale;
        sprite->scale_x = scale;
        sprite->tpage_abr = (u16) (sprite->tpage_abr | 0x20);
        sprite->flags = (u16) (sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        register_node(effect, project_sprite_chain);
        position = effect->position;
        position->x.w.i = (s16) (state->center_x + ((rsin(state->orbit_angle) * 2) >> 8));
        position->y.w.i = (s16) (state->center_y + ((rcos(state->orbit_angle) * 2) >> 8));
        index <<= 3;
        position->z.w.i = state->center_z - index;
        return effect;
    }
    return 0;
}
