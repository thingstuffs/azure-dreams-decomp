#include "dungeon/spell/thunder_blade.h"
#include "dungeon/data.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/jittering.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"
#include "shared/game_work.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"
#include "engine/scene.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/system.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_delay_views.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "shared/object_node.h"
/* Timed target tinting, source-relative arcing motion, and linked effect setup. */

/* The module's entry pointer, the first word of its read-only data. The phase table of the switch below
 * follows it, and then the code. */
void (*const thunder_blade_entry)(TargetTintWork *) = update_thunder_blade_spell;

/* spell.phase of the spell. */
enum TargetTintSpellPhase {
    TARGET_TINT_BEGIN = 0, /* create the effect at the caster */
    TARGET_TINT_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    TARGET_TINT_DELAY = 2, /* wait 18 ticks */
    TARGET_TINT_TINT_TARGET = 3, /* let the target flicker for 17 ticks; with the player off screen go on at once */
    TARGET_TINT_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Start Thunder Blade's arc at the caster, animate the ellipse after release and flash the player's target green
 * and black before restoring its color. */
void update_thunder_blade_spell(TargetTintWork *body) {
    GameWork *game_work;
    s32 phase;
    s32 sound_status;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    ActorRecord *player;

    body->elapsed++;
    phase = body->spell.phase;
    game_work = &g_game_work;
    switch (phase) {
    case TARGET_TINT_BEGIN:
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = player_trail_sprite_commands;
        create_delayed_arc_trail(NODE_HEADER(body->spell.caster), body->spell.context);
        body->spell.phase++;
    /* fallthrough */
    case TARGET_TINT_WAIT_RELEASE:
        if ((*body->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        player = primary_actor_record;

        body->timer = 18;
        player->action_data.halves.high--;
        sound_status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
        if (sound_status != SOUND_STATUS_PAUSED) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        } else {
            play_sound_if_enabled(AUDIO_RESUME_CD);
        }
        primary_actor_record->tail.player.attack_spell_id = body->spell.spell_id;
        body->facing = primary_actor_record->creature.facing;
        body->spell.phase++;
        break;

    case TARGET_TINT_DELAY:
        body->timer--;
        if (body->timer > 0) {
            break;
        }
        body->timer = 16;
        body->spell.phase++;
        break;

    case TARGET_TINT_TINT_TARGET:
        target = primary_actor_record->creature.target;
        if (target != NULL) {
            s32 entry_flags = target->creature.state_flags | ACTOR_NO_STATUS_TINT;
            u32 tint = 0;

            target->creature.state_flags = entry_flags;
            target_sprite = NODE_HEADER(target)->sprite;
            if ((game_work->frame_counter & 1) != 0) {
                tint = 0x0080FF80;
            }
            target_sprite->color.word = tint;
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            body->timer--;
            if (body->timer >= 0) {
                break;
            }
        }
        target = primary_actor_record->creature.target;
        if (target != NULL) {
            u32 clear_effect_mask = ~ACTOR_NO_STATUS_TINT;
            u32 tint = COLOR_NEUTRAL;

            target_sprite = NODE_HEADER(target)->sprite;
            target->creature.state_flags &=
                clear_effect_mask;
            target_sprite->color.word = tint;
        }
        body->spell.phase++;
        break;

    case TARGET_TINT_WAIT_PARTS:
        if (target_tint_part_updates == 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(body);
        }
    }
    if (body->spell.phase >= TARGET_TINT_DELAY) {
        DungeonParameters *parameters = &target_tint_ellipse_parameters;
        GpuRectBuffer ellipse_rect;

        ellipse_rect.words[0] = RECT_WORD(864, 256);
        ellipse_rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(parameters, &ellipse_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        parameters->tex_u += 16;
    }
    target_tint_part_updates = 0;
}

/* Values of LinkedEffectControllerBody.state. */
enum DelayedArcState {
    DELAYED_ARC_TRACK_OWNER = 0, /* The arc tracks its owner until spell release starts the delay */
    DELAYED_ARC_WAIT = 1, /* Hold the launch position for nine updates after release */
    /* Trace eight steps to the anchor in one update, leaving a trail and a flash at arrival */
    DELAYED_ARC_FLY_TO_ANCHOR = 2,
    /* Mark the controller finished after the flash and queue its removal with no further arc step */
    DELAYED_ARC_FINISHED = 3,
};

/* Waits at the caster; nine ticks after release traces an eight-step arc to the player, leaving trail effects,
 * flashes there and removes itself. */
void update_delayed_arc_effect(LinkedEffectControllerBody *self, ObjectPosition *coords) {
    SVECTOR delta;
    s32 target[3];
    s32 start_x;
    s32 start_y;
    s32 start_z;
    SpriteFrameState *sprite;
    s32 iteration;
    ObjectPosition *position;
    ObjectNodeHeader *created;
    SpritePartCommand *table_end;
    SpritePartCommand *trail_commands;
    s32 arc_height;
    s32 global_flags;
    target_tint_part_updates++;

    switch (self->state) {
    case DELAYED_ARC_TRACK_OWNER:
        sprite = self->owner_node->sprite;
        if ((sprite->flags & SPRITE_OFFSCREEN) ||
            get_sprite_attachment_offset(sprite->source, sprite, &delta, 0)) {
            position = self->owner_node->position;
            coords->x.w.i = position->x.w.i;
            coords->y.w.i = position->y.w.i;
            coords->z.w.i = position->z.w.i;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                coords->x.w.i += delta.vx;
                coords->y.w.i += delta.vy;
                coords->z.w.i += delta.vz;
            } else {
                coords->z.w.i -= 32;
            }
        }

        if (*self->context & ACTION_SPELL_RELEASED) {
            self->arc_steps_left = 8;
            self->delay_ticks = 9;
            self->state++;
        }
        return;
    case DELAYED_ARC_WAIT:
        if ((s16)--self->delay_ticks <= 0) {
            self->state++;
        }
        return;
finish:
        coords->x.v = target[0];
        coords->y.v = target[1];
        coords->z.v = target[2];
        spawn_blinking_sprite_flash(coords->x.w.i, coords->y.w.i,
                                    coords->z.w.i);
        NODE_HEADER(self)->flags |= NODE_REMOVE;
        global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        self->state++;
        object_flag_block.flags = global_flags;
        return;

    case DELAYED_ARC_FLY_TO_ANCHOR:
        iteration = 0;
        table_end = &arc_trail_part_commands[7];
        trail_commands = arc_trail_part_commands;
loop_top:
        start_x = coords->x.w.i;
        start_y = coords->y.w.i;
        position = self->anchor->position;
        start_z = coords->z.w.i;
        target[0] = position->x.v;
        target[1] = position->y.v;
        target[2] = (self->ground_height - 0x50) << 16;

        if (get_sprite_attachment_offset(
                actor_direction_sprites[VIEW_DIRECTION(primary_actor_record->creature.facing)],
                self->anchor->sprite, &delta, 0)) {
            target[0] += delta.vx << 16;
            target[1] += delta.vy << 16;
            target[2] += delta.vz << 16;
        }

        coords->x.v +=
            (target[0] - coords->x.v) / self->arc_steps_left;
        coords->y.v +=
            (target[1] - coords->y.v) / self->arc_steps_left;
        arc_height = rsin(self->arc_steps_left * 170);
        coords->z.v +=
            (target[2] - coords->z.v) / self->arc_steps_left -
            (arc_height << 7);

        created = create_jittering_effect(self->last_node, start_x, start_y, start_z,
                                          coords, self->command, TRAIL_BLEND_ADD_QUARTER,
                                          self->last_position, iteration);
        if (created != NULL) {
            self->last_node = created;
            self->last_position = created->position;
        }

        if (--self->arc_steps_left <= 0) {
            goto finish;
        }

        self->command++;
        if (self->command >= table_end) {
            self->command = trail_commands;
        }
        iteration++;
        goto loop_top;
    }
}

/* Set up the delayed arc from the caster to the player, saving the release flags and the player's ground height. */
void create_delayed_arc_trail(ObjectNodeHeader *owner, u16 *context) {
    ObjectNodeHeader *node;
    LinkedEffectControllerBody *child;
    ActorRecord *player;
    SpritePartCommand *command;
    u16 ground_height;

    node = alloc_list_node(NODE_POSITION, &scene_object_list_anchor.next);
    if (node != NULL) {
        child = NODE_BODY(node);
        node->update_callback = update_delayed_arc_effect;
        command = arc_trail_part_commands;
        player = primary_actor_record;
        child->command = command;
        child->owner_node = owner;
        child->anchor = &scene_object_list_anchor;
        ground_height = player->creature.ground_height;
        child->context = context;
        child->last_node = node;
        child->ground_height = ground_height;
    }
}
