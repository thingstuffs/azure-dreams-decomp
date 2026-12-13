/* Noise directional action setup and timed actor visual effects. */
#include "shared/entity.h"
#include "dungeon/monster/noise/start_directional_action_and_record_tile.h"
#include "shared/actor_action_flags.h"
#include "dungeon/monster/noise/directional_attack_frames.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "engine/scene.h"

/* Start the actor's directional action and record the adjacent tile result. */
void start_directional_action_and_record_tile(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;

    actor->movement_queue_state = actor->movement_queue_state & 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && ((try_claim_dungeon_action_slot(actor) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(actor), action_context, 8, 0x300);
        if ((try_claim_dungeon_action_slot(actor) << 0x10) == 0) {
            action_state->action_id = 0x17;
            action_state->action_timer = 0xF;
            action_state->unk_8C.word = 0;
            action_state->action_phase = 0;
            (sprite->frameTable) = &noise_action_23_direction_frames;
            select_sprite_entry(
                sprite,
                *(&noise_action_23_direction_frames + (((s32)(g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7)),
                0);
            sprite->flags = (u16)(sprite->flags | 0x800);
            advance_status_timers(actor);
            actor->pending_turn_updates = actor->pending_turn_updates - 1;
            direction = (actor->facing >> 9) & 7;
            actor->target = find_eligible_actor_at_tile_and_height(
                actor,
                (sprite->tile_x + (u16)dir_step_x[direction]) & 0xFFFF,
                (sprite->tile_y + (u16)dir_step_y[direction]) & 0xFFFF,
                actor->ground_height);
        }
    }
}

/* Advances a timed actor effect, spawning and positioning its visual object before cleanup. */
/* Creates a timed Noise sprite at its target or source, waits 45 ticks, checks the target action, then
 * spends MP. */
void advance_noise_sprite_copy_action(ActorRecord *effect_state, ObjectPosition *position, SpriteFrameState *source_mesh, ActorRecord *actor) {
    SVECTOR delta;
    DepthProjectionWork projection;
    TimedActorVisualEffectBody *effect_body;
    SpriteFrameState *effect_mesh;
    ObjectPosition *anchor_pos;
    SpriteFrameState *owner_sprite;
    ObjectPosition *linked_owner;
    ActorRecord *linked_body;
    ObjectNodeHeader *owner;
    s16 count;
    ObjectNodeHeader *node;
    ObjectPosition *spawn_position;
    s32 anchor_height;
    s32 first_height;
    u16 timer;
    u16 anchor_z;
    u16 flags;
    s32 call_value;
    s32 mesh_flags;
    s32 lookup_value;
    s32 phase;

    owner = NODE_HEADER(effect_state);
    phase = effect_state->action_phase;
    switch (phase) {
    case 0:
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        timer = effect_state->action_timer - 1;
        effect_state->action_timer = timer;
        if (((timer << 16) <= 0) ||
            (source_mesh->flags & 0x8000)) {
            effect_state->action_timer = 0;
            effect_state->action_phase++;
            flags = source_mesh->flags;
            source_mesh->flags = flags & 0xF7FF;
        }
        return;
    case 1:
        if (!(source_mesh->flags & 0x8000)) {
            play_sound_if_enabled(0x80D);
        }
        count = 0;
        do {
            node = allocate_list_node(0x112, &scene_object_list_anchor.next);
            effect_body = NODE_BODY(node);
            if (node == 0) {
                continue;
            }
            effect_body->ticks_remaining = 0x2D;
            effect_body->secondary_ticks = 0x2D;
            node->update_callback = update_effect_visuals_and_lifetime;
            linked_body = actor->target;
            if (linked_body == 0) {
                effect_body->reference_position = position;
                effect_body->use_linked_position = 0;
            } else {
                linked_owner = NODE_HEADER(linked_body)->position;
                effect_body->use_linked_position = 1;
                effect_body->reference_position = linked_owner;
            }
            effect_body->direction = actor->facing;
            effect_mesh = node->sprite;
            anchor_pos = effect_body->reference_position;
            *effect_mesh = *source_mesh;
            mesh_flags = effect_mesh->flags;
            effect_mesh->scale_y = 0x400;
            effect_mesh->scale_x = 0x400;
            effect_mesh->color.c.b = 0x80;
            effect_mesh->color.c.g = 0x80;
            effect_mesh->color.c.r = 0x80;
            effect_mesh->tpage_abr = 0x20;
            effect_mesh->clut = 0xFF80;
            mesh_flags |= 0xC;
            effect_mesh->flags = mesh_flags;
            register_node(node, project_sprite_chain);
            call_value = noise_frame_set_2[0];
            effect_mesh->frameTable = noise_frame_set_2;
            select_sprite_entry(effect_mesh, call_value, 0);
            spawn_position = node->position;
            spawn_position->x.w.i = ((u16)(anchor_pos->x.w.i));
            spawn_position->y.w.i = ((u16)(anchor_pos->y.w.i));
            anchor_z = ((u16)(anchor_pos->z.w.i));
            spawn_position->z.w.i = anchor_z;
            if (actor->target == 0) {
                owner_sprite = owner->sprite;
                if (resolve_record_orientation_or_fallback((struct SpriteAttachmentEntry *)owner_sprite->source,
                                                           owner_sprite, &delta, 0) != 0) {
                    spawn_position->x.w.i += delta.vx;
                    spawn_position->y.w.i += delta.vy;
                    spawn_position->z.w.i += delta.vz;
                }
                projection.position.vx = spawn_position->x.w.i;
                projection.position.vy = spawn_position->y.w.i;
                projection.position.vz = spawn_position->z.w.i;
                first_height = RotTransPers(&projection.position, &projection.screen_xy,
                    &projection.depth_cue, &projection.gte_flag);
                mesh_flags = ((u16)(anchor_pos->x.w.i));
                projection.position.vx = mesh_flags;
                mesh_flags = ((u16)(anchor_pos->y.w.i));
                projection.position.vy = mesh_flags;
                mesh_flags = ((u16)(anchor_pos->z.w.i));
                projection.position.vz = mesh_flags;
                anchor_height = RotTransPers(&projection.position, &projection.screen_xy,
                    &projection.depth_cue, &projection.gte_flag);
                lookup_value = view_direction_depth_biases[((g_game_work.view.camera_rotation.parts.viewAngle + effect_body->direction + 0x100)
                    >> 9) & 7];
                effect_mesh->depth_bias = first_height - anchor_height - (lookup_value << 1);
                continue;
            }
            spawn_position->z.w.i = anchor_z - 0x1E;
            effect_mesh->depth_bias = 4;

        } while (++count < 1);
        effect_state->action_timer = 0x2D;
        effect_state->action_phase++;
        return;
    case 2:
        if (source_mesh->flags & 0xE000) {
            if (source_mesh->frameTable != noise_direction_frames) {
                source_mesh->frameTable = noise_direction_frames;
                source_mesh->flags &= 0xF7FF;
                {
                    u8 *facing_frames = source_mesh->frameTable;
                    select_sprite_entry(source_mesh, facing_frames[((g_game_work.view.camera_rotation.parts.viewAngle
                        + actor->facing + 0x100) >> 9) & 7], 0);
                }
            }
        }
        if (!(source_mesh->flags & 0x8000)) {
            timer = effect_state->action_timer - 1;
            effect_state->action_timer = timer;
            if ((timer << 16) > 0) {
                return;
            }
        }
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        set_record_integer_tile_center(position, source_mesh->tile_x, source_mesh->tile_y);
        if (source_mesh->frameTable != noise_direction_frames) {
            source_mesh->frameTable = noise_direction_frames;
            source_mesh->flags &= 0xF7FF;
            {
                u8 *facing_frames = source_mesh->frameTable;
                select_sprite_entry(source_mesh, facing_frames[((g_game_work.view.camera_rotation.parts.viewAngle
                    + actor->facing + 0x100) >> 9) & 7], 0);
            }
        }
        effect_state->action_phase++;
        return;
    case 3:
    {
        ActorRecord *target = actor->target;
        if (target != 0) {
            try_apply_magic_bind_scaled(actor, target);
        }
        spend_actor_mp(actor, 0x400);
        effect_state->unk_8C.address = update_noise_behavior;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

        return;
    }
    }
}
