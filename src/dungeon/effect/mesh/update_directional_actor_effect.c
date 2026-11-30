#include "dungeon/data.h"
#include "dungeon/effect/mesh.h"
#include "shared/audio_commands.h"
/* Timed target tinting, source-relative arcing motion, and linked effect setup. */
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "modules/dungeon_ovl_19ba800.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/screen.h"
#include "engine/scene.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/system.h"

extern SpritePartCommand D_80024A64[];
extern u16 child_effects_alive_count[];

extern u8 resident_globals_page[];




/* The module's entry pointer: the first word of its read-only data, at the row's own address
 * (retail 0x80024000, the row symbol add_flag_adjusted_target_value).  The phase table of the switch below follows
 * it at 0x80024008 (gcc's .align 3 for jump tables), and the code starts after the table. */
void (*const dungeon_19ba800_entry)(TargetTintWork *) = update_directional_actor_effect;

/* Advances a timed effect sequence, updates the entry tint, and draws the animation. */
void update_directional_actor_effect(TargetTintWork *state_data)
{
    TargetTintWork *state = state_data;
    GameWork *effect_flags;
    s32 phase;
    s32 result;
    ActorRecord *entry;
    SpriteFrameState *child;

    state->elapsed++;
    phase = state->phase;
    effect_flags = &g_game_work;
    switch (phase) {
    case 0:
        /* BYTES: primary_actor_record is typed ActorRecord *; player tail lives past 0xBC. */
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = D_80024A64;
        create_linked_effect_controller(NODE_HEADER(state->owner), state->animation);
        result = (u16)state->phase;
        result++;
        state->phase = result;
    case 1:
        if ((state->animation->flags & 0x80) == 0) {
            break;
        }
        {
            ActorRecord *manager =
                *(void **)(resident_globals_page + 0x14A8);

            state->timer = 0x12;
            result = manager->unk_A4.halves.high.u - 1;
            manager->unk_A4.halves.high.u = result;
        }
        result = read_sound_mode_blocking_status(4);
        if (result != 2) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        } else {
            play_sound_if_enabled(AUDIO_RESUME_CD);
        }
        /* BYTES: Low-byte store into halfword scratch unk_A8. */
        *(u8 *)&primary_actor_record->unk_A8 = state->variant;
        state->facing = primary_actor_record->facing;
        state->phase++;
        break;

    case 2:
        state->timer--;
        if (state->timer > 0) {
            break;
        }
        state->timer = 0x10;
        state->phase++;
        break;

    case 3:
        entry = primary_actor_record->target;
        if (entry != 0) {
            s32 entry_flags = entry->flags1C | 0x10000000;
            u32 tint = 0;

            entry->flags1C = entry_flags;
            child = NODE_HEADER(entry)->sprite;
            if ((effect_flags->frame_counter & 1) != 0) {
                tint = 0x0080FF80;
            }
            child->color.word = tint;
        }
        if ((reference_tile_object.sprite_flags & 0x8000) == 0) {
            state->timer--;
            if (state->timer >= 0) {
                break;
            }
        }
        entry = primary_actor_record->target;
        if (entry != 0) {
            u32 clear_effect_mask = 0xEFFFFFFF;
            u32 tint = 0x00808080;
            s32 entry_flags;

            child = NODE_HEADER(entry)->sprite;
            entry_flags = entry->flags1C & clear_effect_mask;
            entry->flags1C = entry_flags;
            child->color.word = tint;
        }
        state->phase++;
        break;

    case 4:
        if ((s16)child_effects_alive_count[0] == 0) {
            {
                DungeonGlobalStatus *sequence_state = &g_dungeon_status;
                sequence_state->activity_counts.parts.pending_action_count--;
                sequence_state->active_actor = 0;
            }
            NODE_HEADER(state)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
    if (state->phase >= 2) {
        u8 *draw_data = (u8 *)&child_effects_alive_count[2];
        GpuRectBuffer draw_params;

        draw_params.words[0] = 0x01000360;
        draw_params.words[1] = 0x00200020;
        draw_textured_ellipse(draw_data, &draw_params.rect, 1, 0);
        draw_data[8] += 0x10;
    }
    child_effects_alive_count[0] = 0;
}

#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_delay_views.h"

#ifndef NULL
#define NULL 0
#endif





   /* position in update_delayed_arc_effect */

typedef struct S_8199AAD4_4 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_8199AAD4_4;   /* global_flags in update_delayed_arc_effect */

typedef struct S_8199AAD4_5 {
    void * unk_00;
    u8 pad_04[0x4];
    void * unk_08;
} S_8199AAD4_5;   /* entry in update_delayed_arc_effect */


typedef struct Vec3s {
    s16 x;
    s16 y;
    s16 z;
} Vec3s;

extern s32 *actor_direction_sprites;

/* Ordinary declaration: the private selector authenticates this one
 * returning tail by qid/geometry/context instead of using an asm symbol alias. */
extern ObjectNodeHeader *create_jittering_effect(void *, s32, s32, s32, ObjectPosition *, SpritePartCommand *, s16, ObjectPosition *, s32);

/* Updates source-relative position, delays movement, and advances an arc toward the target. */
void update_delayed_arc_effect(LinkedEffectControllerBody *self, ObjectPosition *coords)
{
    u16 delta[3];
    s32 target[3];
    s32 start_x;
    s32 start_y;
    s32 start_z;
    s16 state;
    SpriteFrameState *sprite;
    s32 iteration;
    ObjectPosition *target_node;
    ObjectNodeHeader *call_node;
    ObjectPosition *position;
    s32 *entry_base;
    ObjectNodeHeader *object_entry;
    ObjectNodeHeader *created;
    SpritePartCommand *table_end;
    SpritePartCommand *table_start_2;
    s32 entry_offset;
    s32 arc_height;
    s32 flags_value;
    u16 count;
    u32 position_z;
    u16 tail_z;
    u16 tail_z_2;
    s32 *global_flags;
    void *delta_out;
    child_effects_alive_count[0]++;

    state = self->state.s;
    switch (state) {
    case 0:
        sprite = self->owner_node->sprite;
        if ((sprite->flags & 0x8000) ||
            resolve_record_orientation_or_fallback(sprite->source, sprite, delta, 0)) {
            position = self->owner_node->position;
            coords->x.w.i = position->x.w.i;
            coords->y.w.i = position->y.w.i;
            position_z = (u16)position->z.w.i;
            coords->z.w.i = position_z;

            if (!(sprite->flags & 0x8000)) {
                coords->x.w.i += delta[0];
                coords->y.w.i += delta[1];
                tail_z_2 = coords->z.w.i;
                tail_z_2 += delta[2];
                coords->z.w.i = tail_z_2;
            } else {
                tail_z = position_z - 0x20;

                coords->z.w.i = tail_z;
            }
        }

        if (*self->context & 0x80) {
            self->arc_steps_left.s = 8;
            tail_z = self->state.u;
            target_node = 9;
            self->delay_ticks = target_node;
            self->state.p = tail_z + 1;
        }
        return;
    case 1:
        count = self->delay_ticks - 1;
        self->delay_ticks = count;
        if ((s16)count > 0) {
            return;
        }
        tail_z = self->state.u;
        self->state.p = tail_z + 1;
        return;
finish:
        coords->x.v = target[0];
        coords->y.v = target[1];
        coords->z.v = target[2];
        spawn_blinking_sprite_flash(coords->x.w.i, coords->y.w.i,
                      coords->z.w.i);
        tail_z = NODE_HEADER(self)->flags;
        global_flags = (s32 *)0x80080000;
        NODE_HEADER(self)->flags = tail_z | 0x8000;
        count = self->state.p;
        flags_value = ((S_8199AAD4_4 *)global_flags)->unk_14A0;
        count++;
        flags_value |= 0x8000;
        self->state.p = count;
        ((S_8199AAD4_4 *)global_flags)->unk_14A0 = flags_value;
        return;

    case 2:
        iteration = 0;
        table_end = (SpritePartCommand *)jitter_phase_amplitudes;
        table_start_2 = table_end - 7;
loop_top:
        object_entry = self->anchor;
        start_x = coords->x.w.i;
        start_y = coords->y.w.i;
        target_node = object_entry->position;
        start_z = coords->z.w.i;
        target[0] = target_node->x.v;
        target[1] = target_node->y.v;
        target[2] = (self->ground_height - 0x50) << 16;

        entry_offset = (g_game_work.view.camera_rotation.parts.viewAngle + primary_actor_record->facing + 0x100) >> 7;
        delta_out = delta;
        entry_base = actor_direction_sprites;
        entry_offset &= 0x1C;
        call_node = self->anchor;
        if (resolve_record_orientation_or_fallback(((S_8199AAD4_5 *)(entry_offset + (long)entry_base))->unk_00, call_node->sprite, delta_out,
            0)) {
            target[0] += (s32)(s16)delta[0] << 16;
            target[1] += (s32)(s16)delta[1] << 16;
            target[2] += (s32)(s16)delta[2] << 16;
        }

        coords->x.v +=
            (target[0] - coords->x.v) / self->arc_steps_left.u;
        coords->y.v +=
            (target[1] - coords->y.v) / self->arc_steps_left.u;
        arc_height = rsin(self->arc_steps_left.u * 170);
        coords->z.v +=
            (target[2] - coords->z.v) / self->arc_steps_left.u -
            (arc_height << 7);

        created = create_jittering_effect(self->last_node, start_x, start_y, start_z,
                                coords, self->command, 4,
                                self->last_position, iteration);
        if (created != NULL) {
            self->last_node = created;
            self->last_position = created->position;
        }

        count = self->arc_steps_left.p - 1;
        self->arc_steps_left.p = count;
        if ((s16)count <= 0) {
            goto finish;
        }

        self->command++;
        if (self->command >= table_end) {
            self->command = table_start_2;
        }
        iteration++;
        goto loop_top;
    }
}

#include "shared/object_node.h"

#ifndef NULL
#define NULL 0
#endif


extern SpritePartCommand arc_trail_part_commands[7];

/* Allocate a node and initialize its child with supplied values and shared source data. */
void create_linked_effect_controller(ObjectNodeHeader *node_value, void *child_value)
{
    ObjectNodeHeader *node;
    LinkedEffectControllerBody *child;
    ActorRecord *source;
    SpritePartCommand *command;
    u16 source_value;

    node = allocate_list_node(0x10, &scene_object_list_anchor.next);
    if (node != NULL) {
        child = NODE_BODY(node);
        node->update_callback = update_delayed_arc_effect;
        command = arc_trail_part_commands;
        source = primary_actor_record;
        child->command = command;
        child->owner_node = node_value;
        child->anchor = &scene_object_list_anchor;
        source_value = source->ground_height;
        child->context = child_value;
        child->last_node = node;
        child->ground_height = source_value;
    }
}
