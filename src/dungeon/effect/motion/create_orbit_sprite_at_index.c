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
#include "shared/direction.h"

/* Creates one sprite of a ring around the given center; its angle, height, shade and scale follow from the index. */
void * create_orbit_sprite_at_index(ObjectPosition *origin, s16 index) {
    u8 color_index;
    s32 orbit_index;
    s16 scale;
    s8 shade;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    IndexedColorSpriteBody *orbit;
    ObjectNodeHeader *effect;

    color_index = index;
    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = advance_orbit_and_position;
        orbit = NODE_BODY(effect);
        orbit->center_x = origin->x.w.i;
        orbit->center_y = origin->y.w.i;
        orbit_index = index;
        orbit->center_z = origin->z.w.i;
        orbit->orbit_angle = (orbit_index << 8) % ANGLE_FULL_TURN;
        sprite = effect->sprite;
        color_index <<= 3;
        shade = ~color_index;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = shade;
        select_record_entry_and_value(sprite, high_particle_sprite_entries, 7 - orbit_index % 8);
        scale = (orbit_index << 6) + 0x1000;
        sprite->scale_x = sprite->scale_y = scale;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        register_node(effect, project_sprite_chain);
        position = effect->position;
        position->x.w.i = orbit->center_x + ((rsin(orbit->orbit_angle) * 2) >> 8);
        position->y.w.i = orbit->center_y + ((rcos(orbit->orbit_angle) * 2) >> 8);
        index <<= 3;
        position->z.w.i = orbit->center_z - index;
        return effect;
    }
    return 0;
}
