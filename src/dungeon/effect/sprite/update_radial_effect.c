#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "dungeon/system.h"
#include "shared/direction.h"
#include "shared/audio_commands.h"

/* Values of RadialEffectState.state. */
enum RadialEffectPhase {
    RADIAL_EFFECT_START = 0, /* Play the sound, set the timer to 60 and immediately start spawning spirals */
    RADIAL_EFFECT_EMIT = 1, /* The controller tries to emit eight spiral sprites per tick for 60 ticks */
    /* Wait eight ticks after emission, decrement the pending action count and remove the controller */
    RADIAL_EFFECT_WAIT_REMOVE = 0xFF,
};

/* Try to spawn eight spirals per tick for 60 ticks, then wait eight ticks before removing the controller. */
void update_radial_effect(RadialEffectState *effect) {
    SpriteFrameState *reference_sprite;
    SVECTOR position_offset;
    s32 spawn_index;
    void (*update)(RadialEffectBody *, ObjectPosition *, SpriteFrameState *);
    DungeonGlobalStatus *dungeon_status;

    reference_sprite = &reference_tile_object;
    if (get_sprite_attachment_offset(reference_sprite->source, reference_sprite, &position_offset, 0) != NULL) {
        effect->center.x = view_reference_entity.x.w.i + position_offset.vx;
        effect->center.y = view_reference_entity.y.w.i + position_offset.vy;
        effect->center.z = view_reference_entity.z.w.i + position_offset.vz + 32;
    }

    switch (effect->state) {
    case RADIAL_EFFECT_START:
        play_sound_if_enabled(AUDIO_RADIAL_SWARM);
        effect->timer = 60;
        effect->state += 1;

    /* fallthrough */
    case RADIAL_EFFECT_EMIT:
        spawn_index = DIRECTION_COUNT - 1;
        update = update_spiral_effect;
        dungeon_status = &g_dungeon_status;
        while (spawn_index >= 0) {
            ObjectNodeHeader *object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE,
                                                       &scene_object_list_anchor.next);
            if (object != NULL) {
                SpriteFrameState *sprite;
                RadialEffectBody *spiral;

                object->update_callback = update;
                dungeon_status->activity_counts.parts.pending_action_count += 1;
                register_node(object, project_sprite_chain);
                sprite = object->sprite;
                spiral = NODE_BODY(object);

                object->position->velocity_z.v = WORLD_UNITS(-4);
                sprite->scale_x = sprite->scale_y = ONE * 3 / 8;
                sprite->tpage_abr = BLEND_ADD;
                sprite->frame_entry = &secondary_sprite;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->source = secondary_sprite.source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = effect->color;
                spiral->center = effect->center;
                object->position->z.w.i = effect->center.z;
                spiral->angle = (spawn_index << DIRECTION_SHIFT) + (effect->timer * 0x28);
                spiral->radius.v = 0x180000 - ((60 - effect->timer) << 13);
                spiral->radius_speed.w.i = 6;
                spiral->radius_accel = (effect->timer - 60) << 12;
            }
            spawn_index -= 1;
        }

        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = 8;
            effect->state = RADIAL_EFFECT_WAIT_REMOVE;
        }
        return;
    case RADIAL_EFFECT_WAIT_REMOVE:
        effect->timer--;
        if (effect->timer <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
            NODE_MARK_REMOVE(effect);
        }
        return;
    }
}
