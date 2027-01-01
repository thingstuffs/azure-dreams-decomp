#include "common.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/tile_object.h"
#include "engine/graphics.h"
#include "dungeon/data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/spell/thunder_finger.h"
#include "dungeon/system.h"
#include "slus.h"

/* The spell Thunder Finger: fading green copies of the player stay behind, particles and an ellipse are drawn, and
 * the player and then the target flicker in green. The other routines are the afterimages, their spawner and the
 * fading sparks. */

#define TINT_FLASH_BRIGHT 0x80E080
#define TINT_FLASH_DIM 0x709070
#define TINT_TARGET_HIGHLIGHT 0x80FF80
#define PARTICLE_NODE_FLAGS (NODE_WITH_SPRITE | NODE_EVICTABLE)
#define PARTICLE_SCALE_BASE 0xC00

enum TransitionPhase {
    PHASE_SETUP,
    PHASE_WAIT_RELEASE,
    PHASE_ENTER,
    PHASE_EXIT,
    PHASE_FINISH
};

/* Brightness shared by the center and rim of the Thunder Finger pulse. */
#define FINGER_ELLIPSE_PULSE 0x50 /* Alternate a gray pulse between the center and rim of the ellipse */

void (*const thunder_finger_entry)(struct PaletteTransitionSpellBody *, ObjectPosition *,
                                   SpriteFrameState *) = update_thunder_finger_spell;

const RectTable linked_particle_texture_rects = {{
 {832,320,64,64}, {832,384,64,64},
 {832,448,64,64}, {896,256,64,64},
 {896,320,64,64}, {896,384,64,64},
 {896,448,64,64}, {832,256,64,64}
}};

/* Fades an afterimage sprite and, when its time is up, frees its slot and removes it. */
static void fade_linked_display_sprite(FreeSlotDisplayEffectBody *effect, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    s32 shade;
    u16 ticks_left;

    ticks_left = effect->remaining - 1;
    shade = ((ticks_left << 16) >> 9) / effect->fade_duration;
    palette_transition_part_updated = 1;
    effect->remaining = ticks_left;
    sprite->color.c.g -= 4;
    sprite->color.c.r = sprite->color.c.b = shade;
    if (sprite->depth_bias >= -6) {
        sprite->depth_bias -= 2;
    }
    if ((s16)effect->remaining <= 0) {
        effect->owner->slot_flags[effect->slot_index] = AFTERIMAGE_SLOT_FREE;
        NODE_MARK_REMOVE(effect);
    }
}

/* Draws the player into a free texture slot and leaves it as a green copy that fades; removes the owner when its timer ends. */
static void spawn_green_player_afterimage(DisplaySpawnerEffectBody *owner) {
    s16 draw_origin[2];
    RectTable rect_table = linked_particle_texture_rects;
    s16 slot;
    ObjectNodeHeader *child;
    FreeSlotDisplayEffectBody *child_work;
    SpriteFrameState *display;
    ObjectPosition *player_position;
    ObjectPosition *child_position;

    palette_transition_part_updated = 1;

    slot = 0;
    while (slot < AFTERIMAGE_SLOT_COUNT && owner->slot_flags[slot] != AFTERIMAGE_SLOT_FREE) {
        slot++;
    }

    if (slot != AFTERIMAGE_SLOT_COUNT) {
        owner->slot_flags[slot] = AFTERIMAGE_SLOT_RESERVED;
        draw_origin[0] = rect_table.rect[slot].x + (rect_table.rect[slot].w >> 1);
        draw_origin[1] = rect_table.rect[slot].y + 0x30;
        draw_transformed_sprite_with_clip_rect(primary_actor_record, &rect_table.rect[slot], draw_origin,
                                               CLIP_CLEAR_BACKGROUND, CLIP_SET_PRIORITY);

        child = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (child != NULL) {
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

            player_position = NODE_HEADER(primary_actor_record)->position;
            child_position = child->position;
            child_position->x.v = player_position->x.v;
            child_position->y.v = player_position->y.v;
            child_position->z.v = player_position->z.v;

            display = child->sprite;
            display->scale_x = display->scale_y = ONE;
            display->color.c.r = display->color.c.g = display->color.c.b = COLOR_NEUTRAL_LEVEL;

            child_work->part = free_slot_display_sprite_source;
            display->source = &child_work->part;
            child_work->part.rect.u0 = rect_table.rect[slot].x - 64;
            child_work->part.rect.v0 = rect_table.rect[slot].y;
        }
    }

    if (--owner->timer <= 0) {
        NODE_MARK_REMOVE(owner);
    }
}

/* Create the node that leaves afterimages of the player, placed at its parent's position. */
static void create_green_afterimage_spawner(SpellEffectHeader *parent, ObjectPosition *unused_position,
                                            SpriteFrameState *unused_sprite) {
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    DisplaySpawnerEffectBody *body;
    ObjectPosition *parent_position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->timer = 9;
        body->source_owner = parent;
        object->update_callback = spawn_green_player_afterimage;
        register_node(object, project_sprite_chain);
        sprite = object->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        parent_position = NODE_HEADER(parent)->position;
        position = object->position;
        position->x.v = parent_position->x.v;
        position->y.v = parent_position->y.v;
        position->z.v = parent_position->z.v;
        sprite = object->sprite;
        sprite->scale_y = 0;
        sprite->scale_x = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        body->part = free_slot_display_sprite_source;
        sprite->source = &body->part;
    }
}

/*
 * Clamps nonzero primitive brightness above 64, reduces it by five, and decrements the lifetime.
 * Sets palette_transition_part_updated each update and flags removal when the signed lifetime expires.
 */
static void fade_primitive_effect(TransitionParticlePayload *particle, ObjectPosition *unused_position,
                                  SpriteFrameState *sprite) {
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

/* Five-stage palette and particle transition.
 * ACTOR_NO_STATUS_TINT is a bit of creature.state_flags and works for the target. The updates of the
 * player's action_state_flags change nothing: that member has 16 bits and the mask lies above them. */
void update_thunder_finger_spell(PaletteTransitionSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *game_work = &g_game_work;
    DungeonParameters *ellipse_colors;
    GpuRectBuffer ellipse_rect;
    s16 clip_rect[4];
    s16 destination_xy[2];
    u16 actor_facing;
    s32 sound_request;
    s32 sound_status;
    s32 entry_tint;
    s32 exit_tint;
    s32 target_tint;
    u32 gray_level;
    ObjectPosition *particle_pos;
    ActorRecord *target;
    SpriteFrameState *render_part;
    ObjectNodeHeader *particle;
    TransitionParticlePayload *particle_body;
    ActorRecord *casting_player;
    ActorRecord *player;
    SpriteFrameState *tint_part;

    body->ticks++;
    switch (body->spell.phase) {
    case PHASE_SETUP: /* set the ellipse colours and draw it, then fall into the wait */
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = palette_transition_trail_commands;
        reference_tile_object.depth_bias = 6;
        transition_ellipse_parameters.center_color.c.r = 0;
        transition_ellipse_parameters.center_color.c.g = 0;
        transition_ellipse_parameters.center_color.c.b = 0;
        transition_ellipse_parameters.outer_color.c.r = COLOR_CHANNEL_MAX;
        transition_ellipse_parameters.outer_color.c.g = COLOR_CHANNEL_MAX;
        transition_ellipse_parameters.outer_color.c.b = COLOR_CHANNEL_MAX;
        ellipse_rect.words[0] = RECT_WORD(832, 256);
        ellipse_rect.words[1] = RECT_WORD(64, 64);
        draw_textured_ellipse(&transition_ellipse_parameters, &ellipse_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        palette_transition_part_updated = 1;
        body->spell.phase++;
        /* fallthrough */
    case PHASE_WAIT_RELEASE: /* wait for the trigger bit, then snapshot facing and start the effect */
        if (*body->spell.context & ACTION_SPELL_RELEASED) {
            casting_player = primary_actor_record;
            body->countdown = 20;
            casting_player->action_data.halves.high -= 1; /* halfword counter at +0xA6 (high half of action_data) */
            casting_player->tail.player.attack_spell_id = body->spell.spell_id;
            actor_facing = primary_actor_record->creature.facing;
            body->spell.phase++;
            body->ticks = 0;
            body->facing = actor_facing;
            create_green_afterimage_spawner(&body->spell, position, sprite);
            if (body->overlay_display != NULL) {
                clip_rect[0] = 832;
                clip_rect[1] = 256;
                clip_rect[2] = 64;
                clip_rect[3] = 64;
                destination_xy[0] = 0x360;
                destination_xy[1] = 0x120;
                draw_transformed_sprite_with_clip_rect(body->overlay_display, clip_rect, destination_xy,
                                                       CLIP_KEEP_BACKGROUND, CLIP_SET_PRIORITY);
            }
            if (body->clearing_display != NULL) {
                clip_rect[0] = 832;
                clip_rect[1] = 256;
                clip_rect[2] = 64;
                clip_rect[3] = 64;
                destination_xy[0] = 0x360;
                destination_xy[1] = 0x120;
                draw_transformed_sprite_with_clip_rect(body->clearing_display, clip_rect, destination_xy,
                                                       CLIP_CLEAR_BACKGROUND, CLIP_SET_PRIORITY);
            }
        }
        break;
    case PHASE_ENTER: /* countdown with flickering tint and trailing particles */
        if (body->countdown < 9) {
            if (body->countdown >= 5) {
                player = primary_actor_record;
                entry_tint = TINT_FLASH_BRIGHT;
                player->action_state_flags |= ACTOR_NO_STATUS_TINT;
                tint_part = NODE_HEADER(player)->sprite;
                if (body->countdown & 1) {
                    entry_tint = TINT_FLASH_DIM;
                }
                tint_part->color.word = entry_tint;
            } else {
                tint_part = NODE_HEADER(primary_actor_record)->sprite;
                primary_actor_record->action_state_flags |= ACTOR_NO_STATUS_TINT;
                tint_part->color.word = TINT_FLASH_BRIGHT;
            }
        }
        if (--body->countdown <= 0) {
            body->countdown = 16;
            body->spell.phase++;
        }
        if (body->countdown == 17) {
            sound_status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);
            sound_request = AUDIO_RESUME_CD;
            if (sound_status != SOUND_STATUS_PAUSED) {
                sound_request = AUDIO_PLAY_CD_CUE;
            }
            play_sound_if_enabled(sound_request);
        }
        if ((body->countdown < 9) && (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object,
                                                                   (SVECTOR *)&body->current_x, 0) != NULL)) {
            if (body->countdown >= 7) {
                particle = alloc_flagged_object_node(PARTICLE_NODE_FLAGS);
                particle_body = NODE_BODY(particle);
                if (particle != NULL) {
                    particle_body->lifetime = 1;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_pos = particle->position;
                    particle_pos->x.w.i = body->current_x;
                    particle_pos->y.w.i = body->current_y;
                    particle_pos->z.w.i = body->current_z;
                    particle_pos->x.w.i += view_reference_entity.x.w.i;
                    particle_pos->y.w.i += view_reference_entity.y.w.i;
                    particle_pos->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_CHANNEL_MAX;
                    particle_body->resource = linked_particle_resource_template;
                    render_part->source = &particle_body->resource;
                    particle_body->resource.u0 = 64;
                    particle_body->resource.v0 = 64;
                }
                if (!(body->countdown & 1)) {
                    particle = alloc_flagged_object_node(PARTICLE_NODE_FLAGS);
                    if (particle != NULL) {
                        particle_body = NODE_BODY(particle);
                        particle_body->lifetime = 1;
                        particle->update_callback = fade_primitive_effect;
                        register_node(particle, project_sprite_chain);
                        render_part = particle->sprite;
                        render_part->tpage_abr = BLEND_ADD;
                        render_part->depth_bias = -4;
                        render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        particle_pos = particle->position;
                        particle_pos->x.w.i = body->current_x;
                        particle_pos->y.w.i = body->current_y;
                        particle_pos->z.w.i = body->current_z;
                        particle_pos->x.w.i += view_reference_entity.x.w.i;
                        particle_pos->y.w.i += view_reference_entity.y.w.i;
                        particle_pos->z.w.i += view_reference_entity.z.w.i;
                        render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                        render_part->color.c.r = render_part->color.c.g = render_part->color.c.b =
                            COLOR_NEUTRAL_LEVEL;
                        particle_body->resource = linked_particle_alt_resource_template;
                        render_part->source = &particle_body->resource;
                    }
                }
            } else {
                particle = alloc_flagged_object_node(PARTICLE_NODE_FLAGS);
                particle_body = NODE_BODY(particle);
                if (particle != NULL) {
                    particle_body->lifetime = 12;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_pos = particle->position;
                    particle_pos->x.w.i = body->current_x;
                    particle_pos->y.w.i = body->current_y;
                    particle_pos->z.w.i = body->current_z;
                    particle_pos->x.w.i += view_reference_entity.x.w.i;
                    particle_pos->y.w.i += view_reference_entity.y.w.i;
                    particle_pos->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_CHANNEL_MAX;
                    particle_body->resource = linked_particle_resource_template;
                    render_part->source = &particle_body->resource;
                    particle_body->resource.u0 = 0;
                    particle_body->resource.v0 = 0;
                }
                particle = alloc_flagged_object_node(PARTICLE_NODE_FLAGS);
                if (particle != NULL) {
                    particle_body = NODE_BODY(particle);
                    particle_body->lifetime = 1;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->depth_bias = -4;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_pos = particle->position;
                    particle_pos->x.w.i = body->current_x;
                    particle_pos->y.w.i = body->current_y;
                    particle_pos->z.w.i = body->current_z;
                    particle_pos->x.w.i += view_reference_entity.x.w.i;
                    particle_pos->y.w.i += view_reference_entity.y.w.i;
                    particle_pos->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_NEUTRAL_LEVEL;
                    particle_body->resource = linked_particle_alt_resource_template;
                    render_part->source = &particle_body->resource;
                }
            }
            if (body->countdown < 4) {
                body->midpoint_x = (body->current_x + body->previous_x) / 2;
                body->midpoint_y = (body->current_y + body->previous_y) / 2;
                body->midpoint_z = (body->current_z + body->previous_z) / 2;
                particle = alloc_flagged_object_node(PARTICLE_NODE_FLAGS);
                particle_body = NODE_BODY(particle);
                if (particle != NULL) {
                    particle_body->lifetime = 12;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_pos = particle->position;
                    particle_pos->x.w.i = body->midpoint_x;
                    particle_pos->y.w.i = body->midpoint_y;
                    particle_pos->z.w.i = body->midpoint_z;
                    particle_pos->x.w.i += view_reference_entity.x.w.i;
                    particle_pos->y.w.i += view_reference_entity.y.w.i;
                    particle_pos->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_CHANNEL_MAX;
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
            if (body->countdown < 13) {
                player = primary_actor_record;
                exit_tint = TINT_FLASH_BRIGHT;
                player->action_state_flags |= ACTOR_NO_STATUS_TINT;
                tint_part = NODE_HEADER(player)->sprite;
                if (body->countdown & 1) {
                    exit_tint = TINT_FLASH_DIM;
                }
                tint_part->color.word = exit_tint;
            } else {
                tint_part = NODE_HEADER(primary_actor_record)->sprite;
                primary_actor_record->action_state_flags |= ACTOR_NO_STATUS_TINT;
                tint_part->color.word = TINT_FLASH_BRIGHT;
            }
        }
        if ((body->countdown >= 13) &&
            (get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object,
                                          (SVECTOR *)&body->current_x, 0) != NULL)) {
            particle = alloc_flagged_object_node(PARTICLE_NODE_FLAGS);
            particle_body = NODE_BODY(particle);
            if (particle != NULL) {
                s32 scale;

                particle_body->lifetime = 12;
                if (body->countdown != 13) {
                    particle_body->lifetime = 1;
                }
                particle->update_callback = fade_primitive_effect;
                register_node(particle, project_sprite_chain);
                render_part = particle->sprite;
                render_part->tpage_abr = BLEND_ADD;
                render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle_pos = particle->position;
                particle_pos->x.w.i = body->current_x;
                particle_pos->y.w.i = body->current_y;
                particle_pos->z.w.i = body->current_z;
                particle_pos->x.w.i += view_reference_entity.x.w.i;
                particle_pos->y.w.i += view_reference_entity.y.w.i;
                particle_pos->z.w.i += view_reference_entity.z.w.i;
                scale = (16 - body->countdown) * 0x300 + PARTICLE_SCALE_BASE;
                render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_CHANNEL_MAX;
                render_part->scale_x = render_part->scale_y = scale;
                particle_body->resource = linked_particle_resource_template;
                render_part->source = &particle_body->resource;
                particle_body->resource.u0 = 64;
                particle_body->resource.v0 = 64;
            }
            if (!(body->countdown & 1)) {
                particle = alloc_flagged_object_node(PARTICLE_NODE_FLAGS);
                if (particle != NULL) {
                    particle_body = NODE_BODY(particle);
                    particle_body->lifetime = 1;
                    particle->update_callback = fade_primitive_effect;
                    register_node(particle, project_sprite_chain);
                    render_part = particle->sprite;
                    render_part->tpage_abr = BLEND_ADD;
                    render_part->depth_bias = -4;
                    render_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_pos = particle->position;
                    particle_pos->x.w.i = body->current_x;
                    particle_pos->y.w.i = body->current_y;
                    particle_pos->z.w.i = body->current_z;
                    particle_pos->x.w.i += view_reference_entity.x.w.i;
                    particle_pos->y.w.i += view_reference_entity.y.w.i;
                    particle_pos->z.w.i += view_reference_entity.z.w.i;
                    render_part->scale_x = render_part->scale_y = PARTICLE_SCALE_BASE;
                    render_part->color.c.r = render_part->color.c.g = render_part->color.c.b = COLOR_NEUTRAL_LEVEL;
                    particle_body->resource = linked_particle_alt_resource_template;
                    render_part->source = &particle_body->resource;
                }
            }
        }
        target = primary_actor_record->creature.target;
        if (target != NULL) {
            target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            tint_part = NODE_HEADER(target)->sprite;
            target_tint = 0;
            if (game_work->frame_counter & 1) {
                target_tint = TINT_TARGET_HIGHLIGHT;
            }
            tint_part->color.word = target_tint;
        }
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) || --body->countdown < 0) {
            body->spell.phase = PHASE_FINISH;
        }
        break;
    case PHASE_FINISH: /* restore tints and release the transition */
        if (palette_transition_part_updated == 0) {
            target = primary_actor_record->creature.target;
            if (target != NULL) {
                target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
                tint_part = NODE_HEADER(target)->sprite;
                tint_part->color.word = COLOR_NEUTRAL;
            }
            g_dungeon_status.active_actor = NULL;
            reference_tile_object.depth_bias = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            tint_part = NODE_HEADER(primary_actor_record)->sprite;
            primary_actor_record->action_state_flags &= ~ACTOR_NO_STATUS_TINT;
            tint_part->color.word = COLOR_NEUTRAL;
            NODE_MARK_REMOVE(body);
        } else {
            palette_transition_part_updated = 0;
        }
        break;
    }
    /* From tick 12 on the ellipse is drawn in colours that change with every count, from tick 15 on twice. */
    if ((body->spell.phase >= PHASE_ENTER) && (body->ticks >= 12)) {
        if (!(body->countdown & 1)) {
            ellipse_colors = &transition_ellipse_parameters;
            gray_level = 0;
            ellipse_colors->center_color.c.r = gray_level;
            ellipse_colors->center_color.c.g = gray_level;
            ellipse_colors->center_color.c.b = gray_level;
            gray_level = COLOR_CHANNEL_MAX;
        } else {
            ellipse_colors = &transition_ellipse_parameters;
            gray_level = 0x60;
            ellipse_colors->center_color.c.r = gray_level;
            ellipse_colors->center_color.c.g = gray_level;
            ellipse_colors->center_color.c.b = gray_level;
            gray_level = 0x20;
        }
        ellipse_colors->outer_color.c.r = gray_level;
        ellipse_colors->outer_color.c.g = gray_level;
        ellipse_colors->outer_color.c.b = gray_level;
        ellipse_rect = (GpuRectBuffer){ { RECT_WORD(896, 320), RECT_WORD(64, 64) } };
        draw_textured_ellipse(&transition_ellipse_parameters, &ellipse_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        if (body->ticks >= 15) {
            if (!(body->countdown & 1)) {
                transition_ellipse_parameters.center_color.c.r = 0;
                transition_ellipse_parameters.center_color.c.g = 0;
                transition_ellipse_parameters.center_color.c.b = 0;
                transition_ellipse_parameters.outer_color.c.r = FINGER_ELLIPSE_PULSE;
                transition_ellipse_parameters.outer_color.c.g = FINGER_ELLIPSE_PULSE;
                transition_ellipse_parameters.outer_color.c.b = FINGER_ELLIPSE_PULSE;
            } else {
                transition_ellipse_parameters.center_color.c.r = FINGER_ELLIPSE_PULSE;
                transition_ellipse_parameters.center_color.c.g = FINGER_ELLIPSE_PULSE;
                transition_ellipse_parameters.center_color.c.b = FINGER_ELLIPSE_PULSE;
                transition_ellipse_parameters.outer_color.c.r = 0;
                transition_ellipse_parameters.outer_color.c.g = 0;
                transition_ellipse_parameters.outer_color.c.b = 0;
            }
            ellipse_rect.words[0] = RECT_WORD(896, 384);
            ellipse_rect.words[1] = RECT_WORD(64, 64);
            draw_textured_ellipse(&transition_ellipse_parameters, &ellipse_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        }
    }
}
