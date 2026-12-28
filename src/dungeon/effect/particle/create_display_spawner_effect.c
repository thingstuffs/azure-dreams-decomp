#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/object_node_flags.h"
/* Timed display slots, parent-linked sprites, and a palette and particle transition. */
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/particle/create_display_spawner_effect.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "dungeon/effect/particle.h"
#include "slus.h"
#include "dungeon/system.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/data.h"
#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/screen.h"

void (*const dungeon_19b4800_entry)(struct PaletteTransitionSpellBody *, ObjectPosition *, SpriteFrameState *) = update_thunder_finger_spell;
const RectTable linked_particle_texture_rects = {{
 {0x340,0x140,0x40,0x40}, {0x340,0x180,0x40,0x40},
 {0x340,0x1C0,0x40,0x40}, {0x380,0x100,0x40,0x40},
 {0x380,0x140,0x40,0x40}, {0x380,0x180,0x40,0x40},
 {0x380,0x1C0,0x40,0x40}, {0x340,0x100,0x40,0x40}
}};




/* Fades an afterimage sprite and, when its time is up, frees its slot and removes it. */
void fade_linked_display_sprite(FreeSlotDisplayEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 scale;
    u16 ticks_left;

    ticks_left = effect->remaining - 1;
    scale = ((ticks_left << 0x10) >> 9) / effect->fade_duration;
    palette_transition_part_updated = 1;
    effect->remaining = ticks_left;
    sprite->color.c.g -= 4;
    sprite->color.c.r = sprite->color.c.b = scale;
    if (sprite->depth_bias >= -6) {
        sprite->depth_bias -= 2;
    }
    if ((s16)effect->remaining <= 0) {
        effect->owner->slot_flags[effect->slot_index] = 0;
        NODE_MARK_REMOVE(effect);
    }
}


/* Draws the player into a free texture slot and leaves it as a green copy that fades; removes the owner when its timer ends. */
void spawn_green_player_afterimage(DisplaySpawnerEffectBody *owner) {
    s16 center[2];
    RectTable rect_table = linked_particle_texture_rects;
    s16 slot;
    ObjectNodeHeader *child;
    FreeSlotDisplayEffectBody *child_work;
    SpriteFrameState *display;
    ObjectPosition *source_words;
    ObjectPosition *child_words;


    palette_transition_part_updated = 1;

    slot = 0;
    while (slot < 8 && owner->slot_flags[slot] != 0) {
        slot++;
    }

    if (slot != 8) {
        owner->slot_flags[slot] = 1;
        center[0] = rect_table.rect[slot].x + (rect_table.rect[slot].w >> 1);
        center[1] = rect_table.rect[slot].y + 0x30;
        draw_transformed_sprite_with_clip_rect(primary_actor_record, &rect_table.rect[slot], center, 1, 1);

        child = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (child != 0) {
            child_work = NODE_BODY(child);
            child_work->remaining = 7;
            child_work->fade_duration = 7;
            child_work->slot_index = slot;
            child_work->owner = owner;
            child->update_callback = fade_linked_display_sprite;
            register_node(child, project_sprite_chain);

            display = child->sprite;
            display->depth_bias = 4;
            display->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

            source_words = NODE_HEADER(primary_actor_record)->position;
            child_words = child->position;
            child_words->x.v = source_words->x.v;
            child_words->y.v = source_words->y.v;
            child_words->z.v = source_words->z.v;

            display = child->sprite;
            display->scale_x = display->scale_y = ONE;
            display->color.c.r = display->color.c.g = display->color.c.b = COLOR_NEUTRAL_LEVEL;

            child_work->part = free_slot_display_sprite_source;
            display->source = &child_work->part;
            child_work->part.u0 = rect_table.rect[slot].x - 0x40;
            child_work->part.v0 = rect_table.rect[slot].y;
        }
    }

    if (--owner->timer <= 0) {
        NODE_MARK_REMOVE(owner);
    }
}



/* Create the node that leaves afterimages of the player, placed at its parent's position. */
void create_green_afterimage_spawner(SpellEffectHeader *parent, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    ObjectPosition *position;
    SpriteFrameState *part;
    ObjectNodeHeader *object;
    DisplaySpawnerEffectBody *state;
    ObjectPosition *parent_position;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != 0) {
        state = NODE_BODY(object);
        state->timer = 0x9;
        state->source_owner = parent;
        object->update_callback = spawn_green_player_afterimage;
        register_node(object, project_sprite_chain);
        part = object->sprite;
        part->tpage_abr = BLEND_ADD;
        part->depth_bias = 0;
        part->flags = part->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        parent_position = NODE_HEADER(parent)->position;
        position = object->position;
        position->x.v = parent_position->x.v;
        position->y.v = parent_position->y.v;
        position->z.v = parent_position->z.v;
        part = object->sprite;
        part->scale_y = 0;
        part->scale_x = 0;
        part->color.c.b = 0;
        part->color.c.g = 0;
        part->color.c.r = 0;
        state->part = free_slot_display_sprite_source;
        part->source = &state->part;
    }
}

/*
 * Clamps nonzero primitive brightness above 64, reduces it by five, and decrements the lifetime.
 * Sets palette_transition_part_updated each update and flags removal when the signed lifetime expires.
 */
void fade_primitive_effect(TransitionParticlePayload *particle, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 ticks_left = particle->lifetime;

    palette_transition_part_updated = 1;
    ticks_left -= 1;
    particle->lifetime = ticks_left;

    if (sprite->color.c.r >= 65) {
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 64;
    }

    if (sprite->color.c.r != 0) {
        s32 brightness = sprite->color.c.b - 5;

        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    }

    if (particle->lifetime <= 0) {
        NODE_MARK_REMOVE(particle);
    }
}

#define TINT_FLASH_BRIGHT 0x80E080
#define TINT_FLASH_DIM 0x709070
#define TINT_TARGET_HIGHLIGHT 0x80FF80
#define PARTICLE_NODE_FLAGS (NODE_WITH_SPRITE | NODE_EVICTABLE)
#define PARTICLE_SCALE_BASE 0xC00

enum TransitionPhase {
    PHASE_SETUP,
    PHASE_WAIT_CONFIRM,
    PHASE_ENTER,
    PHASE_EXIT,
    PHASE_FINISH
};

/*
 * Five-stage palette and particle transition. Before each player tint write, the actor's
 * action_state_flags halfword is loaded through a self-assignment to preserve the read without an
 * extra store.
 */
void update_thunder_finger_spell(PaletteTransitionSpellBody *body, ObjectPosition *source_position, SpriteFrameState *source_sprite) {
    GameWork *transition_flags = &g_game_work;
    PaletteControl *first_palette;
    GpuRectBuffer upload_rect;
    s16 source_rect[4];
    s16 destination_xy[2];
    u16 actor_facing;
    u32 midpoint_sum_x, midpoint_sum_y;
    s32 sound_request;
    s32 sound_mode;
    s16 count_after_tick;
    s16 remaining;
    s32 scale_countdown;
    s32 tint_countdown;
    s32 entry_tint;
    s32 exit_tint;
    s32 target_tint;
    u32 upload_value;
    ObjectPosition *position;
    ActorRecord *target;
    SpriteFrameState *render_part;
    ObjectNodeHeader *particle;
    TransitionParticlePayload *particle_body;
    ActorRecord *actor;
    ActorRecord *player;
    SpriteFrameState *tint_part;

    body->ticks++;
    switch (body->spell.phase) {
    case PHASE_SETUP: /* initialise palette/tint state, then fall into the wait */
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = palette_transition_trail_commands;
        reference_tile_object.depth_bias = 6;
        transition_ellipse_parameters.center_r = 0;
        transition_ellipse_parameters.center_g = 0;
        transition_ellipse_parameters.center_b = 0;
        transition_ellipse_parameters.outer_r = 0xFF;
        transition_ellipse_parameters.outer_g = 0xFF;
        transition_ellipse_parameters.outer_b = 0xFF;
        upload_rect.words[0] = RECT_WORD(0x340, 0x100);
        upload_rect.words[1] = RECT_WORD(0x40, 0x40);
        draw_textured_ellipse(&transition_ellipse_parameters, &upload_rect, 1, 0);
        palette_transition_part_updated = 1;
        body->spell.phase++;
        /* fallthrough */
    case PHASE_WAIT_CONFIRM: /* wait for the trigger bit, then snapshot facing and start the effect */
        if (*body->spell.context & ACTION_SPELL_RELEASED) {
            actor = primary_actor_record;
            body->countdown = 0x14;
            actor->action_data.halves.high -= 1; /* halfword counter at +0xA6 (high half of action_data) */
            actor->tail.player.attack_spell_id = body->spell.spell_id;
            actor_facing = primary_actor_record->creature.facing;
            body->spell.phase++;
            body->ticks = 0;
            body->facing = actor_facing;
            create_green_afterimage_spawner(&body->spell, source_position, source_sprite);
            if (body->overlay_display != 0) {
                source_rect[0] = 0x340;
                source_rect[1] = 0x100;
                source_rect[2] = 0x40;
                source_rect[3] = 0x40;
                destination_xy[0] = 0x360;
                destination_xy[1] = 0x120;
                draw_transformed_sprite_with_clip_rect(body->overlay_display, source_rect, destination_xy, 0, 1);
            }
            if (body->clearing_display != 0) {
                source_rect[0] = 0x340;
                source_rect[1] = 0x100;
                source_rect[2] = 0x40;
                source_rect[3] = 0x40;
                destination_xy[0] = 0x360;
                destination_xy[1] = 0x120;
                draw_transformed_sprite_with_clip_rect(body->clearing_display, source_rect, destination_xy, 1, 1);
            }
        }
        break;
    case PHASE_ENTER: /* countdown with flickering tint and trailing particles */
        if (body->countdown < 9) {
            if (body->countdown >= 5) {
                player = primary_actor_record;
                entry_tint = TINT_FLASH_BRIGHT;
                player->action_state_flags = player->action_state_flags; /* BYTES: +0x98 write-back: retail reads the field, the unchanged store compiles away */
                tint_part = NODE_HEADER(player)->sprite;
                tint_countdown = (u16) body->countdown;
                if (tint_countdown & 1) {
                    entry_tint = TINT_FLASH_DIM;
                }
                tint_part->color.word = entry_tint;
            } else {
                tint_part = NODE_HEADER(primary_actor_record)->sprite;
                entry_tint = TINT_FLASH_BRIGHT;
                primary_actor_record->action_state_flags = primary_actor_record->action_state_flags; /* BYTES: +0x98 write-back: retail reads the field, the unchanged store compiles away */
                tint_part->color.word = entry_tint;
            }
        }
        count_after_tick = body->countdown - 1;
        body->countdown = count_after_tick;
        if (count_after_tick <= 0) {
            body->countdown = 0x10;
            body->spell.phase++;
        }
        if (body->countdown == 0x11) {
            sound_mode = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
            sound_request = AUDIO_RESUME_CD;
            if (sound_mode != SOUND_STATUS_PAUSED) {
                sound_request = AUDIO_PLAY_CD_CUE;
            }
            play_sound_if_enabled(sound_request);
        }
        if ((body->countdown < 9) && (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&body->current_x, 0) != 0)) {
            if (body->countdown >= 7) {
                particle = allocate_flagged_object_node(PARTICLE_NODE_FLAGS);
                particle_body = NODE_BODY(particle);
                if (particle != 0) {
                    particle_body->lifetime = 1;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    position = particle->position;
                    position->x.w.i = body->current_x;
                    position->y.w.i = body->current_y;
                    position->z.w.i = body->current_z;
                    position->x.w.i += view_reference_entity.x.w.i;
                    position->y.w.i += view_reference_entity.y.w.i;
                    position->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = 0xFF;
                    particle_body->resource = linked_particle_resource_template;
                    render_part->source = &particle_body->resource;
                    particle_body->resource.u0 = 0x40;
                    particle_body->resource.v0 = 0x40;
                }
                if (!(body->countdown & 1)) {
                    particle = allocate_flagged_object_node(PARTICLE_NODE_FLAGS);
                    if (particle != 0) {
                        particle_body = NODE_BODY(particle);
                        particle_body->lifetime = 1;
                        particle->update_callback = fade_primitive_effect;
                        register_node(particle, project_sprite_chain);
                        render_part = particle->sprite;
                        render_part->tpage_abr = BLEND_ADD;
                        render_part->depth_bias = -4;
                        render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        position = particle->position;
                        position->x.w.i = body->current_x;
                        position->y.w.i = body->current_y;
                        position->z.w.i = body->current_z;
                        position->x.w.i += view_reference_entity.x.w.i;
                        position->y.w.i += view_reference_entity.y.w.i;
                        position->z.w.i += view_reference_entity.z.w.i;
                        render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                        render_part->color.c.r = render_part->color.c.g = render_part->color.c.b =
                            COLOR_NEUTRAL_LEVEL;
                        particle_body->resource = linked_particle_alt_resource_template;
                        render_part->source = &particle_body->resource;
                    }
                }
            } else {
                particle = allocate_flagged_object_node(PARTICLE_NODE_FLAGS);
                particle_body = NODE_BODY(particle);
                if (particle != 0) {
                    particle_body->lifetime = 0xC;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    position = particle->position;
                    position->x.w.i = body->current_x;
                    position->y.w.i = body->current_y;
                    position->z.w.i = body->current_z;
                    position->x.w.i += view_reference_entity.x.w.i;
                    position->y.w.i += view_reference_entity.y.w.i;
                    position->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = 0xFF;
                    particle_body->resource = linked_particle_resource_template;
                    render_part->source = &particle_body->resource;
                    particle_body->resource.u0 = 0;
                    particle_body->resource.v0 = 0;
                }
                particle = allocate_flagged_object_node(PARTICLE_NODE_FLAGS);
                if (particle != 0) {
                    particle_body = NODE_BODY(particle);
                    particle_body->lifetime = 1;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->depth_bias = -4;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    position = particle->position;
                    position->x.w.i = body->current_x;
                    position->y.w.i = body->current_y;
                    position->z.w.i = body->current_z;
                    position->x.w.i += view_reference_entity.x.w.i;
                    position->y.w.i += view_reference_entity.y.w.i;
                    position->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_NEUTRAL_LEVEL;
                    particle_body->resource = linked_particle_alt_resource_template;
                    render_part->source = &particle_body->resource;
                }
            }
            if (body->countdown < 4) {
                midpoint_sum_x = body->current_x + body->previous_x;
                body->midpoint_x = (s32)(midpoint_sum_x + (midpoint_sum_x >> 31)) >> 1;
                midpoint_sum_y = body->current_y + body->previous_y;
                body->midpoint_y = (s32)(midpoint_sum_y + (midpoint_sum_y >> 31)) >> 1;
                body->midpoint_z = (body->current_z + body->previous_z) / 2;
                particle = allocate_flagged_object_node(PARTICLE_NODE_FLAGS);
                particle_body = NODE_BODY(particle);
                if (particle != 0) {
                    particle_body->lifetime = 0xC;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    position = particle->position;
                    position->x.w.i = body->midpoint_x;
                    position->y.w.i = body->midpoint_y;
                    position->z.w.i = body->midpoint_z;
                    position->x.w.i += view_reference_entity.x.w.i;
                    position->y.w.i += view_reference_entity.y.w.i;
                    position->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = 0xFF;
                    particle_body->resource = linked_particle_resource_template;
                    render_part->source = &particle_body->resource;
                    particle_body->resource.u0 = 0;
                    particle_body->resource.v0 = 0;
                }
            }
            body->previous_x = body->current_x;
            body->previous_y = body->current_y;
            body->previous_z = body->current_z;
        }
        break;
    case PHASE_EXIT: /* tint flicker, growing particles, target highlight */
        if (body->countdown >= 7) {
            if (body->countdown < 0xD) {
                player = primary_actor_record;
                exit_tint = TINT_FLASH_BRIGHT;
                player->action_state_flags = player->action_state_flags; /* BYTES: +0x98 write-back: retail reads the field, the unchanged store compiles away */
                tint_part = NODE_HEADER(player)->sprite;
                tint_countdown = (u16) body->countdown;
                if (tint_countdown & 1) {
                    exit_tint = TINT_FLASH_DIM;
                }
                tint_part->color.word = exit_tint;
            } else {
                tint_part = NODE_HEADER(primary_actor_record)->sprite;
                exit_tint = TINT_FLASH_BRIGHT;
                primary_actor_record->action_state_flags = primary_actor_record->action_state_flags; /* BYTES: +0x98 write-back: retail reads the field, the unchanged store compiles away */
                tint_part->color.word = exit_tint;
            }
        }
        if ((body->countdown >= 0xD) && (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object, (SVECTOR *)&body->current_x, 0) != 0)) {
            particle = allocate_flagged_object_node(PARTICLE_NODE_FLAGS);
            particle_body = NODE_BODY(particle);
            if (particle != 0) {
                particle_body->lifetime = 0xC;
                if (body->countdown != 0xD) {
                    particle_body->lifetime = 1;
                }
                particle->update_callback = fade_primitive_effect;
                register_node(particle, project_sprite_chain);
                render_part = particle->sprite;
                render_part->tpage_abr = BLEND_ADD;
                render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                position = particle->position;
                position->x.w.i = body->current_x;
                position->y.w.i = body->current_y;
                position->z.w.i = body->current_z;
                position->x.w.i += view_reference_entity.x.w.i;
                position->y.w.i += view_reference_entity.y.w.i;
                position->z.w.i += view_reference_entity.z.w.i;
                scale_countdown = body->countdown;
                render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = 0xFF;
                render_part->scale_x = render_part->scale_y = (((0x10 - scale_countdown) * 0x300) + PARTICLE_SCALE_BASE);
                particle_body->resource = linked_particle_resource_template;
                render_part->source = &particle_body->resource;
                particle_body->resource.u0 = 0x40;
                particle_body->resource.v0 = 0x40;
            }
            if (!(body->countdown & 1)) {
                particle = allocate_flagged_object_node(PARTICLE_NODE_FLAGS);
                if (particle != 0) {
                    particle_body = NODE_BODY(particle);
                    particle_body->lifetime = 1;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->depth_bias = -4;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    position = particle->position;
                    position->x.w.i = body->current_x;
                    position->y.w.i = body->current_y;
                    position->z.w.i = body->current_z;
                    position->x.w.i += view_reference_entity.x.w.i;
                    position->y.w.i += view_reference_entity.y.w.i;
                    position->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_NEUTRAL_LEVEL;
                    particle_body->resource = linked_particle_alt_resource_template;
                    render_part->source = &particle_body->resource;
                }
            }
        }
        target = primary_actor_record->creature.target;
        if (target != 0) {
            target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            tint_part = NODE_HEADER(target)->sprite;
            target_tint = 0;
            if (transition_flags->frame_counter & 1) {
                target_tint = TINT_TARGET_HIGHLIGHT;
            }
            tint_part->color.word = target_tint;
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) || (remaining = body->countdown - 1, body->countdown = remaining, (remaining < 0))) {
            body->spell.phase = PHASE_FINISH;
        }
        break;
    case PHASE_FINISH: /* restore tints and release the transition */
        if (palette_transition_part_updated == 0) {
            target = primary_actor_record->creature.target;
            if (target != 0) {
                target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
                tint_part = NODE_HEADER(target)->sprite;
                tint_part->color.word = COLOR_NEUTRAL;
            }
            g_dungeon_status.active_actor = 0;
            reference_tile_object.depth_bias = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            tint_part = NODE_HEADER(primary_actor_record)->sprite;
            primary_actor_record->action_state_flags = primary_actor_record->action_state_flags; /* BYTES: +0x98 write-back: retail reads the field, the unchanged store compiles away */
            tint_part->color.word = COLOR_NEUTRAL;
            NODE_MARK_REMOVE(body);
        } else {
            palette_transition_part_updated = 0;
        }
        break;
    }
    /* From tick 12 on the ellipse is drawn in colours that change with every count, from tick 15 on twice. */
    if ((body->spell.phase >= PHASE_ENTER) && (body->ticks >= 0xC)) {
        if (!(body->countdown & 1)) {
            first_palette = &transition_ellipse_parameters;
            upload_value = 0;
            first_palette->center_r = upload_value;
            first_palette->center_g = upload_value;
            first_palette->center_b = upload_value;
            upload_value = 0xFF;
        } else {
            first_palette = &transition_ellipse_parameters;
            upload_value = 0x60;
            first_palette->center_r = upload_value;
            first_palette->center_g = upload_value;
            first_palette->center_b = upload_value;
            upload_value = 0x20;
        }
        first_palette->outer_r = upload_value;
        first_palette->outer_g = upload_value;
        first_palette->outer_b = upload_value;
        upload_rect = (GpuRectBuffer) {0x01400380, 0x00400040};
        draw_textured_ellipse(&transition_ellipse_parameters, &upload_rect, 1, 0);
        if (body->ticks >= 0xF) {
            if (!(body->countdown & 1)) {
                transition_ellipse_parameters.center_r = 0;
                transition_ellipse_parameters.center_g = 0;
                transition_ellipse_parameters.center_b = 0;
                transition_ellipse_parameters.outer_r = 0x50;
                transition_ellipse_parameters.outer_g = 0x50;
                transition_ellipse_parameters.outer_b = 0x50;
            } else {
                transition_ellipse_parameters.center_r = 0x50;
                transition_ellipse_parameters.center_g = 0x50;
                transition_ellipse_parameters.center_b = 0x50;
                transition_ellipse_parameters.outer_r = 0;
                transition_ellipse_parameters.outer_g = 0;
                transition_ellipse_parameters.outer_b = 0;
            }
            upload_rect.words[0] = RECT_WORD(0x380, 0x180);
            upload_rect.words[1] = RECT_WORD(0x40, 0x40);
            draw_textured_ellipse(&transition_ellipse_parameters, &upload_rect, 1, 0);
        }
    }
}
