#include "sdk/libgpu.h"
#include "shared/sprite_source.h"
#include "dungeon/effect/motion.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "common.h"
#include "m2c_compat.h"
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
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/message.h"
#include "sdk/libc.h"

typedef struct {
    s16 x;
    s16 y;
} Position2;

#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/effect/sprite/rotating_entries.h"
extern void draw_transformed_sprite_with_clip_rect(void *sprite, void *clip_rect, void *screen_pos, s32 clear_bg, s16 draw_flags);

extern RECT D_8017086C;
#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"

#include "dungeon/monster/mandara.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"

/* Spawns and rotates an object, emits particles, then restores the actor state. */
/* Targets a monster ahead, rotates it amid green particles, attempts confusion, and spends Mandara's MP
 * before restoring movement. */
void cast_mandara_spin_spell(ActorRecord *effect, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    RECT spawn = D_8017086C;
    Position2 center;
    s32 state;
    ActorRecord *spawned_object;
    ActorRecord *rotating_object;
    ObjectPosition *particle_pos;
    ObjectNodeHeader *effect_alloc;
    void *effect_body;
    MandaraWavyStripBody *effect_data;
    u8 *direction_table;
    SpriteFrameState *tile;
    void *context;
    void *previous_context;
    s32 random;
    void *result;
    s32 height;
    s32 ticks_left;

    state = effect->action_phase;
    switch (state) {
    case 0:
        spawned_object = scan_actor_along_heading(actor, sprite->tile_x,
            sprite->tile_y, actor->facing, 0x10);
        actor->target = spawned_object;
        direction_table = mandara_direction_frames;
        sprite->frameTable = direction_table;
        select_sprite_entry(sprite,
            direction_table[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        if (sprite->flags & 0x8000) {
            effect->action_phase = 2;
            return;
        }

        effect->action_phase = 1;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        if (actor->target == 0) {
            return;
        }

        result = append_entity_display_text(actor, context = get_unused_text_buffer());
        previous_context = context;
        context = result;
        result = expand_text_control_codes(dungeon_mandara_merry_dance_tail_message, context);
        clear_byte_and_advance(result);
        display_text_with_fullwidth_adjustment(previous_context);
        play_sound_if_enabled(0x60A);

        tile = NODE_HEADER(actor->target)->sprite;
        actor->target_tile_x = tile->tile_x;
        actor->target_tile_y = tile->tile_y;
        center.x = spawn.x + (spawn.w >> 1);
        center.y = spawn.y + (spawn.h >> 1);
        draw_transformed_sprite_with_clip_rect(effect, &spawn, &center, 1, 0);

        effect_alloc = allocate_list_node(0x201, &scene_object_list_anchor.next);
        if (effect_alloc == 0) {
            return;
        }
        register_node(effect_alloc, draw_layered_wavy_object_strips);
        effect_alloc->update_callback = fade_out_timed_effect;
        effect_body = NODE_BODY(effect_alloc);
        effect_data = effect_body;
        effect_data->target_x = (sprite->tile_x << 6) + 0x20;
        effect_data->target_y = (sprite->tile_y << 6) + 0x20;
        {
            register u32 color;
            s32 countdown;
            u16 motion_param;
            color = 0x00808080;
            motion_param = motion->z.w.i;
            countdown = 0x3C;
            effect_data->color = color;
            effect_data->ticks_remaining = countdown;
            effect_data->vertical_motion = motion_param;
            effect->action_timer = countdown;
            return;
        }

    case 1:
        rotating_object = actor->target;
        if ((rotating_object != 0) && (effect->action_timer < 0x34)) {
            rotating_object->facing =
                (rotating_object->facing + 0x200) & 0x3FFF;
            effect_alloc = allocate_list_node(0x312, &scene_object_list_anchor.next);
            if (effect_alloc != 0) {
                MandaraParticleBody *particle;

                register_node(effect_alloc, project_sprite_chain);
                effect_body = NODE_BODY(effect_alloc);
                tile = effect_alloc->sprite;
                effect_alloc->update_callback = retire_finished_sprite_effect;

                random = rand();
                {
                    s32 tile_x = actor->target_tile_x;
                    effect_alloc->position->x.w.i =
                        (tile_x << 6) + (random % 64);
                }
                random = rand();
                {
                    s32 tile_y = actor->target_tile_y;
                    effect_alloc->position->y.w.i =
                        (tile_y << 6) + (random % 64);
                }
                particle_pos = effect_alloc->position;
                height = sample_terrain_surface_height(((u16)(particle_pos->x.w.i)),
                    ((u16)(particle_pos->y.w.i)), -0x400);
                {
                    s32 height_random = rand();
                    height -= height_random % 95;
                    height -= 0x20;
                }
                effect_alloc->position->z.w.i = height;

                tile->scale_y = 0xC04;
                tile->scale_x = 0xC04;
                tile->tpage_abr = 0x60;
                tile->frame_entry = rotating_particle_sprite_entries;
                tile->flags |= 0x0C;
                {
                    void *texture_word = rotating_particle_sprite_entries[0].source;
                    tile->frame_index = 0;
                    tile->frame_ticks = 0;
                    tile->color.word = 0x00208020;
                    tile->source = texture_word;
                }
                particle = effect_body;
                particle->unk_9A = 0;
            }
        }
        ticks_left = (u16)effect->action_timer - 1;
        effect->action_timer = ticks_left;
        if ((ticks_left << 16) > 0) {
            return;
        }
        effect->action_phase++;
        return;

    case 2:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        actor->target_tile_y = 0;
        actor->target_tile_x = 0;
        spend_actor_mp(actor, 0x800);
        {
            void *actor_to_reset;
            actor_to_reset = actor;
            effect->unk_8C.address = update_mandara_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor_to_reset);
        }
        if (actor->pending_turn_updates == 0) {
            actor->action_flags &= 0x7FFF;
        } else {
            actor_update_node_cursor = NODE_HEADER(actor);
        }

        spawned_object = actor->target;
        if (spawned_object != 0) {
            try_apply_confusion_status(spawned_object, 0x28, 0x10);
        }

        return;
    default:
        return;
    }
}
