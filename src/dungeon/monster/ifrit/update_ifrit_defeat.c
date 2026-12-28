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



#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/audio_commands.h"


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
    RECT rect = ifrit_texture_rects[0];
    SignedPair16 center;
    ObjectNodeHeader *node;
    ActorImpactEffectBody *particle;
    SpriteFrameState *particle_sprite;
    IfritStripEffectBody *strip;
    s32 i;

    if (!(sprite->flags & SPRITE_OFFSCREEN) && body->action_phase == IFRIT_DEFEAT_PLAY_OUT) {
        body->tail.scratch.ifrit.scatter_radius += 0x12;
        for (i = 3; i >= 0; i--) {
            node = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            if (node != NULL) {
                register_node(node, project_sprite_chain);
                node->update_callback = tick_object_motion_and_expire;
                node->position->x.w.i = position->x.w.i + (rand() & 0x3F) - 0x20;
                node->position->y.w.i = position->y.w.i + (rand() & 0x3F) - 0x20;
                node->position->z.w.i = position->z.w.i - rand() % (body->tail.scratch.ifrit.scatter_radius +
                                                                    0x60) - 0x10;
                particle = NODE_BODY(node);
                particle->color_step = 0x40404;
                particle->lifetime = 6;
                particle_sprite = node->sprite;
                particle_sprite->animation_resource = sprite->animation_resource;
                particle_sprite->scale_x = particle_sprite->scale_y = ONE;
                particle_sprite->flags = sprite->flags;
                particle_sprite->clut = sprite->clut;
                particle_sprite->tpage_abr = BLEND_ADD;
                particle_sprite->color.word = 0x505050;
                particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                select_sprite_entry(particle_sprite, 0x2E, 0);
            }
        }
    }
    switch (body->action_phase) {
    case IFRIT_DEFEAT_WAIT:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            break;
        }
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            if (!(entity->creature.property_flags & ACTOR_STAND_IN)) {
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
        center.x = rect.x + (rect.w >> 1);
        center.y = rect.y + (rect.h >> 1);
        draw_transformed_sprite_with_clip_rect(body, &rect, &center, 1, 0);
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->color.word = 0xC0C0C0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->clut -= CLUT_ROWS(2);
        body->action_phase++;
        play_sound_if_enabled(AUDIO_DEFEAT_2);
        node = allocate_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
        if (node == NULL) {
            break;
        }
        register_node(node, render_linked_textured_strips);
        node->update_callback = update_ifrit_strip_peak_and_pinch;
        strip = NODE_BODY(node);
        strip->origin.vx = position->x.w.i;
        strip->origin.vy = position->y.w.i;
        strip->origin.vz = position->z.w.i;
        strip->profile_peak.v = 0;
        strip->profile_velocity = -0x40000;
        strip->profile_accel = -0x18000;
        strip->remaining_ticks = 20;
        strip->pinch_offset.v = 0;
        break;
    case IFRIT_DEFEAT_FADE_OUT:
        entity->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        sprite->color.word -= 0x101010;
        if (sprite->color.c.r <= 0x10) {
            body->action_timer = 10;
            body->action_phase++;
        }
        break;
    case IFRIT_DEFEAT_REMOVE:
        body->action_timer--;
        if (body->action_timer > 0) {
            break;
        }
        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        distribute_experience_and_report_gains(entity);
        detach_record_and_update_slot_state(entity);
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                              (entity->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                                   : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(entity);
        NODE_MARK_REMOVE(entity);
        break;
    }
}
