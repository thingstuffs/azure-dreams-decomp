#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/scene/effect.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"

/* Spawn a half-size additive trail particle just off the source, with half its x speed and a random vertical speed. */
void old_tako_create_trail_particle(ObjectPosition *source_motion) {
    u32 color;
    u16 flags;
    void *source_entry;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    ObjectNodeHeader *slot;

    slot = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (slot != NULL) {
        slot->update_callback = old_tako_move_particle_until_animation_ends;
        old_minigame_register_node(slot, old_minigame_project_sprite_chain);
        motion = slot->position;
        sprite = slot->sprite;
        motion->x.v = source_motion->x.v + (-0x70000);
        motion->y.v = source_motion->y.v + (-0x30000);
        motion->z.v = source_motion->z.v;
        motion->velocity_x.v = source_motion->velocity_x.v >> 1;
        motion->velocity_z.v = ((old_minigame_rand() & 0x1FF) - 0x100) << 10;
        color = 0x00800000;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        flags = sprite->flags;
        sprite->frame_entry = offset_seed_effect_frames;
        sprite->flags = flags | (SPRITE_FLIP_X | SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS);
        source_entry = offset_seed_effect_frames_source_alias[0];
        color |= 0x80F0;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = color;
        sprite->source = source_entry;
    }
}
/* The sprite color starts at 0x00800000 and is ORed with 0x80F0 before assignment. */
