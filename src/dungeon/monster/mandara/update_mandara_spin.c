#include "sdk/libgpu.h"
#include "dungeon/spell/ladown/mirrored_sprites_and_target_fade.h"
#include "shared/vector.h"
#include "shared/sprite_source.h"
#include "dungeon/effect/motion.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/message.h"
#include "sdk/libc.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/effect/sprite/rotating_entries.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"

#include "dungeon/monster/mandara.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the spin. */
enum MandaraSpinPhase {
    MANDARA_SPIN_BEGIN = 0, /* find the target, set the frames, show the message, create a wavy picture of Mandara at its own tile; off screen go to FINISH */
    MANDARA_SPIN_SPIN = 1, /* after a short wait, turn the target and create particles until the ticks run out */
    MANDARA_SPIN_FINISH = 2, /* wait for the end of the frames, spend MP, give control back, try to confuse the
                              * target */
};

/* Mandara looks ahead for an actor, spins it amid green particles (off screen the spin is skipped), then spends MP
 * and tries to confuse it. */
void update_mandara_spin(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    RECT clip_rect = {832, 256, 64, 128};
    SignedPair16 center;
    ActorRecord *target;
    ActorRecord *rotating_object;
    ObjectPosition *particle_pos;
    ObjectNodeHeader *effect_alloc;
    void *effect_body;
    MandaraWavyStripBody *strip_state;
    u8 *direction_table;
    SpriteFrameState *target_or_particle;
    void *message_start;
    s32 random;
    void *message_cursor;
    s16 height;
    ActorRecord *actor_alias;

    switch (body->action_phase) {
    case MANDARA_SPIN_BEGIN:
        target = scan_actor_along_heading(actor, sprite->tile_x,
            sprite->tile_y, actor->creature.facing, 0x10);
        actor->creature.target = target;
        direction_table = mandara_direction_frames;
        SELECT_VIEW_FRAMES(sprite, direction_table, actor->creature.facing);
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = MANDARA_SPIN_FINISH;
            return;
        }

        body->action_phase = MANDARA_SPIN_SPIN;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        if (actor->creature.target == 0) {
            return;
        }

        message_cursor = get_unused_text_buffer();
        message_start = message_cursor;
        message_cursor = append_entity_display_text(actor, message_cursor);
        message_cursor = expand_text_control_codes(dungeon_mandara_merry_dance_tail_message, message_cursor);
        clear_byte_and_advance(message_cursor);
        display_text_with_fullwidth_adjustment(message_start);
        play_sound_if_enabled(AUDIO_MANDARA_SPIN);

        target_or_particle = NODE_HEADER(actor->creature.target)->sprite;
        actor->creature.target_tile_x = target_or_particle->tile_x;
        actor->creature.target_tile_y = target_or_particle->tile_y;
        center.x = clip_rect.x + (clip_rect.w >> 1);
        center.y = clip_rect.y + (clip_rect.h >> 1);
        draw_transformed_sprite_with_clip_rect(body, &clip_rect, &center, CLIP_CLEAR_BACKGROUND, CLIP_KEEP_PRIORITY);

        effect_alloc = allocate_list_node(NODE_PLAIN_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect_alloc == 0) {
            return;
        }
        register_node(effect_alloc, draw_layered_wavy_object_strips);
        effect_alloc->update_callback = fade_out_timed_effect;
        effect_body = NODE_BODY(effect_alloc);
        strip_state = effect_body;
        strip_state->position.vx = tile_center(sprite->tile_x);
        strip_state->position.vy = tile_center(sprite->tile_y);
        {
            u32 color;
            s32 countdown;
            u16 start_z;
            color = COLOR_NEUTRAL;
            start_z = motion->z.w.i;
            countdown = 0x3C;
            strip_state->color = color;
            strip_state->ticks_remaining = countdown;
            strip_state->position.vz = start_z;
            body->action_timer = countdown;
            return;
        }

    case MANDARA_SPIN_SPIN:
        rotating_object = actor->creature.target;
        if ((rotating_object != 0) && (body->action_timer < 0x34)) {
            rotating_object->creature.facing =
                (rotating_object->creature.facing + ANGLE_STEP) & 0x3FFF;
            effect_alloc = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (effect_alloc != 0) {
                s32 tile_x;
                s32 tile_y;
                s32 height_random;
                void *particle_source;
                MandaraParticleBody *particle;

                register_node(effect_alloc, project_sprite_chain);
                effect_body = NODE_BODY(effect_alloc);
                target_or_particle = effect_alloc->sprite;
                effect_alloc->update_callback = retire_finished_sprite_effect;

                random = rand();
                tile_x = actor->creature.target_tile_x;
                effect_alloc->position->x.w.i =
                    (tile_x << TILE_SHIFT) + (random % TILE_SIZE);
                random = rand();
                tile_y = actor->creature.target_tile_y;
                effect_alloc->position->y.w.i =
                    (tile_y << TILE_SHIFT) + (random % TILE_SIZE);
                particle_pos = effect_alloc->position;
                height = sample_terrain_surface_height(particle_pos->x.w.i, particle_pos->y.w.i, TERRAIN_FROM_TOP);
                height_random = rand();
                height -= height_random % 95;
                height -= 0x20;
                effect_alloc->position->z.w.i = height;

                target_or_particle->scale_x = target_or_particle->scale_y = 0xC04;
                target_or_particle->tpage_abr = BLEND_ADD_QUARTER;
                target_or_particle->frame_entry = rotating_particle_sprite_entries;
                target_or_particle->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_source = rotating_particle_sprite_entries[0].source;
                target_or_particle->frame_index = 0;
                target_or_particle->frame_ticks = 0;
                target_or_particle->color.word = 0x00208020;
                target_or_particle->source = particle_source;
                particle = effect_body;
                particle->unread_byte = 0;
            }
        }
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        body->action_phase++;
        return;

    case MANDARA_SPIN_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        spend_actor_mp(actor, MP_POINTS(8));
        actor_alias = actor;
        body->action_callback.handler = update_mandara_behavior;
        g_dungeon_status.active_actor = 0;
        advance_status_timers(actor_alias);
        if (actor->creature.pending_turn_updates == 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

        target = actor->creature.target;
        if (target != 0) {
            try_apply_confusion_status(target, CONFUSION_MANDARA_THRESHOLD, 0x10);
        }

        return;
    default:
        return;
    }
}
