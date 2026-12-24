#include "shared/vector.h"
#include "dungeon/effect/sprite/advance_timed_visual_effect.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/ifrit.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"
#include "dungeon/system.h"

#include "dungeon/effect/particle/display_copy_records.h"

extern Rect ifrit_texture_rects;


#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/map_cell_flags.h"


/* ActorRecord.action_phase of ACTOR_STATE_DEFEAT. */
enum IfritDefeatPhase {
    IFRIT_DEFEAT_WAIT = 0, /* wait for other actions */
    IFRIT_DEFEAT_PLAY_OUT = 1, /* throw sparks until the end of the defeat frames */
    IFRIT_DEFEAT_FADE_OUT = 2, /* fade out */
    IFRIT_DEFEAT_REMOVE = 3, /* wait ten ticks, give experience, remove */
};

/* Updates an entity's particles, projectile, and fade-out sequence before removing it. */
/* Animates Ifrit's defeat with particles and a projectile, fades the sprite, awards experience, and
 * removes the actor. */
void update_ifrit_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity)
{
    Rect rect;
    SignedPair16 center;
    s32 particles_left;
    ObjectNodeHeader *spawned_object;
    void *particle_callback;
    ActorImpactEffectBody *particle_state;
    SpriteFrameState *particle_render;
    IfritStripEffectBody *projectile_state;

    DungeonGlobalStatus *effect_list;
    s32 random_offset;
    u32 frames_left;
    u16 projectile_y;
    u16 projectile_z;
    void *center_object;
    Rect *rect_ptr;
    SignedPair16 *center_ptr;
    s16 center_y;

    rect = ifrit_texture_rects;

    if (!(sprite->flags & SPRITE_OFFSCREEN) &&
        body->action_phase == IFRIT_DEFEAT_PLAY_OUT) {
        particles_left = 3;
        particle_callback = tick_object_motion_and_expire;
        body->tail.scratch.ifrit.scatter_radius += 0x12;
        while (particles_left >= 0) {
            spawned_object = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            if (spawned_object != 0) {
                struct SpriteBundle **owner;
                u16 source_z;
                s32 draw_command;
                s32 draw_param;

                register_node(spawned_object, project_sprite_chain);
                spawned_object->update_callback = particle_callback;

                random_offset = rand();
                spawned_object->position->x.w.i =
                    position->x.w.i + (random_offset & 0x3F) - 0x20;

                random_offset = rand();
                spawned_object->position->y.w.i =
                    position->y.w.i + (random_offset & 0x3F) - 0x20;

                random_offset = rand();

                random_offset %= body->tail.scratch.ifrit.scatter_radius + 0x60;
                particle_render = 0x00040404;
                source_z = position->z.w.i;
                spawned_object->position->z.w.i =
                    source_z - random_offset - 0x10;

                particle_state = NODE_BODY(spawned_object);
                particle_state->color_step = particle_render;
                particle_state->lifetime = 6;

                particle_render = spawned_object->sprite;
                owner = sprite->animation_resource;
                draw_command = 0x2E;
                particle_render->animation_resource = owner;
                particle_render->scale_x = particle_render->scale_y = ONE;
                particle_render->flags = sprite->flags;
                draw_param = sprite->clut;
                particle_render->tpage_abr = BLEND_ADD;
                particle_render->color.word = 0x00505050;
                particle_render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_render->clut = draw_param;
                select_sprite_entry(particle_render, draw_command, 0);
            }
            particles_left--;
        }
    }

    switch (body->action_phase) {
    case IFRIT_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            break;
        }
        if (entity->flags14 & ACTOR_PARTY_MEMBER) {
            if (!(entity->flags14 & ACTOR_STAND_IN)) {
                announce_familiar_defeat(entity);
            }
        }
        body->action_phase++;
                        /* fallthrough */
    case IFRIT_DEFEAT_PLAY_OUT:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }
        body->tail.scratch.ifrit.scatter_radius = 0;

        center_object = body;
        rect_ptr = &rect;
        center_ptr = &center;
        center.x = rect.x + (rect.w >> 1);
        center_y = rect.y + (rect.h >> 1);
        center.y = center_y;
        draw_transformed_sprite_with_clip_rect(center_object, rect_ptr, center_ptr, 1, 0);

        entity->flags1C |= ACTOR_NO_STATUS_TINT;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->color.word = 0x00C0C0C0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->clut -= 0x80;
        body->action_phase++;
        play_sound_if_enabled(0x806);

        spawned_object = allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
        if (spawned_object == 0) {
            break;
        }
        register_node(spawned_object, render_linked_textured_strips);
        spawned_object->update_callback = advance_effect_with_gravity;
        projectile_state = NODE_BODY(spawned_object);
        projectile_state->origin.vx = position->x.w.i;
        projectile_y = position->y.w.i;
        projectile_state->origin.vy = projectile_y;
        projectile_z = position->z.w.i;
        projectile_state->profile_peak.v = 0;
        projectile_state->profile_velocity = -0x40000;
        projectile_state->profile_accel = -0x18000;
        projectile_state->remaining_ticks = 0x14;
        projectile_state->pinch_offset.v = 0;
        projectile_state->origin.vz = projectile_z;
        break;

    case IFRIT_DEFEAT_FADE_OUT:
        entity->flags1C |= ACTOR_NO_STATUS_TINT;
        sprite->color.word += 0xFFEFEFF0;
        if (sprite->color.c.r < 0x11) {
            body->action_timer = 10;
            body->action_phase++;
        }
        break;

    case IFRIT_DEFEAT_REMOVE:
        frames_left = (u16)body->action_timer - 1;
        body->action_timer = frames_left;
        if ((s16)frames_left > 0) {
            break;
        }
        effect_list = &g_dungeon_status;
        if (effect_list->pending_display_owner == NODE_HEADER(entity)) {
            (*(u32 *)&effect_list->pending_display_owner) &= ~DISPLAY_OWNER_BUSY;
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
            (entity->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        break;
    }
}
