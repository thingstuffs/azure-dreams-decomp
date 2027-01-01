#include "engine/graphics.h"
#include "dungeon/spell/gaia_shoot.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/travel.h"
#include "dungeon/effect/travel/warp_event.h"
#include "shared/gpu_packets.h"
#include "shared/sprite_source.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/object_node.h"
#include "shared/dungeon_height_query.h"
#include "shared/gpu_packets.h"
#include "shared/dungeon_effect_status.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/effect/state.h"
#include "dungeon/item/position.h"
#include "dungeon/system.h"
#include "engine/scene.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/travel/warp_phase_effect.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dir_step.h"
#include "sdk/libgte_matrix.h"
#include "sdk/memory.h"
#include "sdk/abs.h"
#include "dungeon/effect/screen/transform_shade_and_queue_model_quads.h"
#include "dungeon/effect/travel/waving_segment_body.h"
#include "shared/actor_property_flags.h"
#include "engine/resource.h"
#include "sdk/libgte.h"

enum {
    WARP_TRAIL_AIM = 0,
    WARP_TRAIL_APPROACH = 1,
    WARP_TRAIL_FADE_GREEN = 2,
    WARP_TRAIL_LAUNCH = 3
};
#define WARP_PIECE_COUNT 12
#define WARP_TRAIL_COUNT 9

/* Effects of one multi-part spell: view tint, trail sprites, linked attack pieces that cross tiles, particle trails
 * and color fades. */

void (*const gaia_shoot_entry)(struct EventState *event) = update_gaia_shoot_spell;

/* The module entry occupies the
 * first read-only word. The aligned switch
 * table follows, before the code. */

/* spell.phase of the warp. */
enum WarpSpellPhase {
    WARP_SPELL_BEGIN = 0,
    WARP_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the effect */
    WARP_SPELL_DELAY = 2, /* wait 17 ticks */
    WARP_SPELL_START_LIGHT = 3, /* start the way back to the plain view colour */
    WARP_SPELL_LIGHTEN_VIEW = 4, /* give the view its plain colour in 32 ticks */
    WARP_SPELL_WAIT_PARTS = 5, /* wait until no part is left, then remove */
};

/* Advances a dungeon event through setup, activation, timed color fades, and cleanup. */
void update_gaia_shoot_spell(EventState *event) {
    GpuRectBuffer setup;
    GameWork *game_work;

    game_work = &g_game_work;
    switch (event->spell.phase) {
    case WARP_SPELL_BEGIN: {
        ActorRecord *player;
        u8 event_option;

        setup.words[0] = RECT_WORD(928, 256);
        setup.words[1] = RECT_WORD(32, 64);
        decode_and_upload_image(warp_effect_texture_image, &setup.rect);
        upload_vram_row_and_cache(warp_effect_palette_row, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
        player = primary_actor_record;
        warp_effect_active_flag = 1;
        event_option = event->spell.variant;
        warp_position_phase = 0;
        warp_attack_option = event_option;
        warp_spell_caster = event->spell.caster;
        ((PlayerRecord *)player)->trail_sprite_source = NULL;
        player->tail.player.attack_spell_id = event->spell.spell_id;
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;
        event->spell.phase++;
    }
    /* fallthrough */
    case WARP_SPELL_WAIT_RELEASE:
        if ((*event->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        event->result = create_warp_phase_effect(NODE_HEADER(event->spell.caster)->position, event->spell.caster);
        if (event->result == NULL) {
            break;
        }
        event->tint_dimming = -1;
        event->tint_dim_ticks = 32;
        event->post_cue_countdown = 16;
        primary_actor_record->action_data.halves.high--;
        event->spell.phase++;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        break;

    case WARP_SPELL_DELAY:
        event->post_cue_countdown--;
        if (event->post_cue_countdown >= 0) {
            break;
        }
        event->spell.phase++;
        break;

    case WARP_SPELL_START_LIGHT:
        warp_effect_active_flag = 0;
        event->tint_restore_ticks = 32;
        event->tint_dimming = 0;
        event->spell.phase++;
        break;

    case WARP_SPELL_LIGHTEN_VIEW:
        game_work->view.tint.c.r += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.c.r) / event->tint_restore_ticks;
        game_work->view.tint.c.b += (COLOR_NEUTRAL_LEVEL - game_work->view.tint.c.b) / event->tint_restore_ticks;
        event->tint_restore_ticks--;
        if (event->tint_restore_ticks > 0) {
            break;
        }
        game_work->view.tint.c.r = game_work->view.tint.c.b = COLOR_NEUTRAL_LEVEL;
        event->spell.phase++;
        break;

    case WARP_SPELL_WAIT_PARTS:
        if ((s16)warp_effect_counters[0] == 0) {
            g_dungeon_status.active_actor = NULL;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(event);
        }
    }
    if (event->tint_dimming < 0) {
        game_work->view.tint.c.r += (0x20 - game_work->view.tint.c.r) / event->tint_dim_ticks;
        game_work->view.tint.c.b += (0x20 - game_work->view.tint.c.b) / event->tint_dim_ticks;
        event->tint_dim_ticks--;
        if (event->tint_dim_ticks <= 0) {
            event->tint_dimming = 0;
        }
    }
    warp_effect_counters[0] = 0;
}

/* Values of WarpPhaseEffectBody.phase. */
enum WarpSourcePhase {
    WARP_SOURCE_SPAWN_TRAILS = 0, /* Make the nine trails, then turn the drawing on */
    WARP_SOURCE_BRIGHTEN = 1, /* Raise the source flash by 32 per color channel until red reaches 192 */
    WARP_SOURCE_FADE = 2, /* Dim the source flash by 16 per tick and remove it at black */
};

/* Follows the source sprite's offset and spawns the nine warp trail sprites, then brightens and fades
   the effect. */
void spawn_warp_trails_then_flash_sprite(WarpPhaseEffectBody *body, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    s16 mode;
    u16 mode_value;
    ObjectPosition *source_position;
    SpriteFrameState *source_sprite;

    warp_effect_counters[0]++;
    mode = body->phase;
    mode_value = body->phase;

    if (mode == WARP_SOURCE_SPAWN_TRAILS) {
        source_sprite = body->source_node->sprite;
        if (body->initialized == 0) {
            if (get_sprite_attachment_offset(source_sprite->source, source_sprite,
                                             &body->offset, 0) == NULL) {
                if (source_sprite->flags & SPRITE_OFFSCREEN) {
                    body->offset.vz = -64;
                }
            }
            body->initialized = 1;
        }

        source_position = body->source_node->position;
        position->x.w.i =
            source_position->x.w.i + body->offset.vx;
        position->y.w.i =
            source_position->y.w.i + body->offset.vy;
        position->z.w.i =
            source_position->z.w.i + body->offset.vz;
        if (spawn_nine_warp_trail_sprites(position) != NULL) {
            register_node(NODE_HEADER(body), project_sprite_chain);
            body->phase++;
            return;
        }
    } else if (mode == WARP_SOURCE_BRIGHTEN) {
        if ((u8)sprite->color.word < 0xC0) {
            sprite->color.word += 0x202020;
            return;
        }
        body->phase = mode_value + 1;
        return;
    } else if (mode == WARP_SOURCE_FADE) {
        sprite->color.word += 0xFFEFEFF0;
        if ((u8)sprite->color.word == 0) {
            NODE_MARK_REMOVE(body);
        }
    }
}

/* Draws the warp ellipse and creates its sprite at the given position, linked to the caster. Returns the effect's
 * body, or NULL. */
struct WarpPhaseEffectBody *create_warp_phase_effect(ObjectPosition *source_pos, ActorRecord *caster) {
    GpuRectBuffer rect;
    ObjectNodeHeader *object;
    WarpPhaseEffectBody *body;
    ObjectPosition *pos;
    SpriteFrameState *sprite;
    struct WarpPhaseEffectBody *result;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        rect.words[0] = RECT_WORD(832, 256);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&warp_phase_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);

        pos = object->position;
        object->update_callback = spawn_warp_trails_then_flash_sprite;
        pos->x.w.i = source_pos->x.w.i;
        pos->y.w.i = source_pos->y.w.i;
        pos->z.w.i = source_pos->z.w.i;

        sprite = object->sprite;
        sprite->source = warp_sprite_entries;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        body = NODE_BODY(object);
        body->source_node = NODE_HEADER(caster);
    }

    result = NULL;
    if (object != NULL) {
        result = NODE_BODY(object);
    }
    return result;
}

/* spawn_warp_trail_sprites uses spawn_actor to select sampling or creation of one sprite. */
enum WarpTrailMode {
    WARP_PATH_SAMPLE = 0, /* Collect the attachment position and build the path at the last sample */
    WARP_PATH_SPRITE = 1, /* Spawn a single fading sprite at the supplied coordinates */
};

/* warp_trail_spawn_counter selects the first and last samples of a four-tick path. */
enum WarpPathSample {
    WARP_PATH_CAPTURE_SAMPLE = 0, /* Save the first attachment position as the end of the curved trail */
    WARP_PATH_EMIT_SAMPLE = 3, /* Spawn the curve from the fourth sample back to the saved position */
};

/* WarpTrailMotion.segment_index places the trail sprites at successive fractions of the path. */
enum WarpTrailSpacing {
    WARP_TRAIL_LAST_STEP = 7, /* Put the oversized final sprite at the same endpoint as the preceding one */
    WARP_TRAIL_STEPS = 8, /* Divide the path into this many steps and give the sprites this many travel ticks */
};

/* Moves one warp trail sprite to a point before the player, flashes there and fades it; the first one then creates
 * the linked pieces. */
void update_warp_trail_sprite(WarpTrailMotion *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR delta;
    SVECTOR target_or_offset;
    ActorRecord *entity;
    SpriteFrameState *source;

    (*warp_effect_counters)++;

    switch (motion->state) {
    case WARP_TRAIL_AIM:
        target_or_offset.vx = view_reference_entity.x.w.i;
        target_or_offset.vy = view_reference_entity.y.w.i;
        entity = &dungeon_player_actor->actor;
        target_or_offset.vz = entity->creature.ground_height - 80;

        get_sprite_attachment_offset(
            actor_direction_sprites[VIEW_DIRECTION(entity->creature.facing)],
            &reference_tile_object, &delta, 0);

        target_or_offset.vx += delta.vx;
        motion->target_x = target_or_offset.vx;
        target_or_offset.vy += delta.vy;
        motion->target_y = target_or_offset.vy;
        target_or_offset.vz += delta.vz;
        motion->target_z = target_or_offset.vz;
        motion->state++;

    /* fallthrough */
    case WARP_TRAIL_APPROACH:
        position->velocity_x.w.i +=
            (motion->current_x +
             ((motion->target_x - motion->current_x) / WARP_TRAIL_STEPS) *
                 (motion->segment_index + 1) -
             position->velocity_x.w.i) /
            motion->timer;

        position->velocity_y.w.i +=
            (motion->current_y +
             ((motion->target_y - motion->current_y) / WARP_TRAIL_STEPS) *
                 (motion->segment_index + 1) -
             position->velocity_y.w.i) /
            motion->timer;

        position->velocity_z.w.i +=
            (motion->current_z +
             ((motion->target_z - motion->current_z) / WARP_TRAIL_STEPS) *
                 (motion->segment_index + 1) -
             position->velocity_z.w.i) /
            motion->timer;

        motion->current_x += (position->velocity_x.w.i - motion->current_x) >> 2;
        position->x.w.i = motion->current_x;
        motion->current_y += (position->velocity_y.w.i - motion->current_y) >> 2;
        position->y.w.i = motion->current_y;
        motion->current_z += (position->velocity_z.w.i - motion->current_z) >> 2;
        position->z.w.i = motion->current_z;

        motion->timer--;
        if (motion->timer > 0) {
            return;
        }
        spawn_blinking_sprite_flash(motion->target_x, motion->target_y, motion->target_z);
        motion->timer = 5;
        motion->state++;
        return;
    case WARP_TRAIL_FADE_GREEN:
        sprite->color.c.g -= sprite->color.c.g / motion->timer;
        motion->timer--;
        if (motion->timer > 0) {
            return;
        }
        if (motion->segment_index == 0) {
            sprite->color.c.g = 0;
            motion->effect_timer = 4;
            warp_trail_spawn_counter = WARP_PATH_CAPTURE_SAMPLE;
            motion->state++;
            return;
        }
        break;

    case WARP_TRAIL_LAUNCH:
        source = &reference_tile_object;
        if (get_sprite_attachment_offset(source->source, source, &target_or_offset, 0) != NULL) {
            spawn_warp_trail_sprites(
                view_reference_entity.x.w.i + target_or_offset.vx,
                view_reference_entity.y.w.i + target_or_offset.vy,
                view_reference_entity.z.w.i + target_or_offset.vz,
                dungeon_player_actor->actor.creature.facing, WARP_PATH_SAMPLE);
        }

        motion->effect_timer--;
        if (motion->effect_timer > 0) {
            return;
        }
        create_linked_sprite_pieces(
            view_reference_entity.x.w.i,
            view_reference_entity.y.w.i,
            view_reference_entity.z.w.i - 32,
            dungeon_player_actor->actor.creature.facing);

        break;
    default:
        return;
    }

    (NODE_HEADER(motion)->flags) |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}

/* Spawn the nine trail sprites at the source position, the last one larger, each a slightly different
 * green. */
ObjectNodeHeader *spawn_nine_warp_trail_sprites(ObjectPosition *origin) {
    s32 i;
    void (*handler)(WarpTrailMotion *, ObjectPosition *, SpriteFrameState *);
    u8 *sprite_source;
    s32 last_index;
    ObjectNodeHeader *obj;
    s32 shade;
    u16 scale;
    u16 x;
    u16 y;
    u16 z;
    SpriteFrameState *render;
    WarpTrailMotion *part;
    ObjectPosition *coords;

    i = 0;
    handler = update_warp_trail_sprite;
    sprite_source = warp_sprite_entries;
    last_index = WARP_TRAIL_STEPS;
    while (i < WARP_TRAIL_COUNT) {
        obj = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (obj != NULL) {
            obj->update_callback = handler;
            register_node(obj, draw_linked_segment_aligned_quads);
            coords = obj->position;
            x = origin->x.w.i;
            part = NODE_BODY(obj);
            coords->x.w.i = x;
            coords->velocity_x.w.i = x;
            part->current_x = x;
            y = origin->y.w.i;
            coords->y.w.i = y;
            coords->velocity_y.w.i = y;
            part->current_y = y;
            z = origin->z.w.i;
            coords->z.w.i = z;
            coords->velocity_z.w.i = z;
            part->current_z = z;
            render = obj->sprite;
            render->source = sprite_source;
            if (i != last_index) {
                render->scale_y = ONE / 8;
            } else {
                render->scale_y = ONE / 2;
            }
            shade = -0x80 - (last_index - i) * 4;
            scale = render->scale_y;
            render->color.c.g = shade;
            render->scale_x = scale;
            part->segment_index = i;
            if (i == last_index) {
                part->segment_index = WARP_TRAIL_LAST_STEP;
            }
            part->timer = last_index;
        }
        i += 1;
    }
    return obj;
}

/* Moves the effect while it is above the floor, slows it by 8 each update and removes it when the speed runs
 * out. */
void update_effect_motion_and_speed(MotionRecord *motion, ObjectPosition *position) {
    u16 update_count = warp_effect_counters[0];
    u16 z = position->z.w.i;
    u16 x = position->x.w.i;
    u16 y = position->y.w.i;

    warp_effect_counters[0] = update_count + 1;
    if (position->z.w.i < sample_terrain_surface_height(x, y, z + 2)) {
        position->x.v -= (dir_step_x[motion->direction] * motion->speed) << 11;
        position->y.v -= (dir_step_y[motion->direction] * motion->speed) << 11;
        position->z.v += (0xC0 - motion->speed) << 10;
    }

    motion->speed -= 8;
    if (motion->speed <= 0) {
        NODE_MARK_REMOVE(motion);
    }
}

/* Spawn two pairs of effects at random offsets around the source. */
void spawn_warp_scatter_and_screen_copies(ObjectNodeHeader *parent, s16 direction, s32 color) {
    s32 remaining;
    ObjectNodeHeader *effect;
    MotionRecord *body;
    SpriteFrameState *sprite;
    for (remaining = 2; remaining > 0; remaining--) {
        effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != NULL) {
            effect->update_callback = update_effect_motion_and_speed;
            register_node(effect, project_sprite_chain);
            body = NODE_BODY(effect);
            effect->position->x.w.i = (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i = (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i = (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            sprite = effect->sprite;
            sprite->source = warp_scatter_sprite_source;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = color;
            sprite->depth_bias = 8;
            body->direction = direction;
            body->speed = (rand() & 0xFF) | 0x80;
        }
    }
    for (remaining = 2; remaining > 0; remaining--) {
        effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
        if (effect != NULL) {
            effect->update_callback = update_effect_motion_and_speed;
            register_node(effect, queue_linked_visible_rectangle_copies);
            body = NODE_BODY(effect);
            effect->position->x.w.i = (parent->position->x.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->y.w.i = (parent->position->y.w.i + (rand() & 0x3F)) - 0x20;
            effect->position->z.w.i = (parent->position->z.w.i + (rand() & 0x3F)) - 0x20;
            body->copy.width = 32;
            body->copy.height = 32;
            body->copy.delta_x = 1;
            body->copy.delta_y = 0;
            body->direction = direction;
            body->speed = (rand() & 0xFF) | 0x80;
        }
    }
}

/* Copies the owner's position and packed colour each update; removes itself once the owner is marked for
 * removal. */
void copy_follower_owner_position_and_color(OwnerPositionedSpriteBody *body, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    ObjectNodeHeader *owner;
    ObjectPosition *owner_pos;
    s32 owner_done;

    owner = body->owner;
    owner_done = owner->flags & NODE_REMOVE;
    warp_effect_counters[0]++;
    if (owner_done != 0) {
        NODE_MARK_REMOVE(body);
        return;
    }
    sprite->color.word = owner->sprite->color.word;
    owner_pos = body->owner->position;
    position->x.w.i = owner_pos->x.w.i;
    position->y.w.i = owner_pos->y.w.i;
    position->z.w.i = owner_pos->z.w.i;
}

/* Creates an object at its owner's position and initializes its sprite and angle. */
void create_warp_follower_sprite(ObjectNodeHeader *owner, s16 angle) {
    GpuRectBuffer rect;
    ObjectNodeHeader *spawned;
    SpriteFrameState *sprite;
    OwnerPositionedSpriteBody *body;

    spawned = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner->next);
    if (spawned != NULL) {
        spawned->update_callback = copy_follower_owner_position_and_color;
        register_node(spawned, project_sprite_chain);
        spawned->position->x.w.i = owner->position->x.w.i;
        spawned->position->y.w.i = owner->position->y.w.i;
        spawned->position->z.w.i = owner->position->z.w.i;
        sprite = spawned->sprite;
        sprite->source = warp_follower_sprite_source;
        sprite->scale_x = sprite->scale_y = ONE * 5 / 2;
        sprite->depth_bias = 8;
        sprite->angle_z = angle + ANGLE_QUARTER_TURN;
        body = NODE_BODY(spawned);
        sprite->color.word = COLOR_NEUTRAL;
        body->owner = owner;
        body->angle = angle;
        rect.words[0] = RECT_WORD(832, 320);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&warp_follower_ellipse_first_pass_parameters, &rect, ELLIPSE_KEEP_RECT, ELLIPSE_OPAQUE);
        draw_textured_ellipse(&warp_follower_ellipse_second_pass_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
    }
}

/* Values of LinkedWarpProjectileBody.phase. */
enum WarpShotPhase {
    WARP_SHOT_FADE_IN = 0, /* Brighten the moving lead piece to neutral over four ticks while checking new tiles */
    /* Fly across tiles, hit nearby actors with water damage and leave a trail until blocked or out of range */
    WARP_SHOT_FLY = 1,
    /* Behind the last tile the shot flies on for three ticks while its first piece fades */
    WARP_SHOT_FADE_MOVING = 2,
    WARP_SHOT_FADE_STOPPED = 3, /* Stop at a blocked or floorless tile and fade for four ticks before removal */
};

/* Projectile update: the lead piece fades in, flies, hits monsters on the new tiles it enters until its hits are used
 * up, and fades out; a linked piece copies the piece it follows. */
void update_warp_projectile_and_water_hits(LinkedWarpProjectileBody *entity, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    ObjectPosition warp_params;
    SVECTOR zero_vec;
    s32 transform_flags;
    s16 phase;
    s16 tiles_left;
    s32 tile_y;
    s8 frame_index;
    s8 trigger_frame;
    u8 tint;
    u8 next_tint;
    u8 tint_out;
    u8 next_tint_out;
    u16 saved_x;
    u16 saved_y;
    ActorRecord *node;
    LinkedWarpProjectileBody *linked_body;
    ObjectNodeHeader *attached;
    ObjectPosition *attached_position;
    SpriteFrameState *other_sprite;
    void *head;
    ObjectNodeHeader *linked_node;

    linked_node = entity->linked_node;
    if (linked_node == NULL) {
        phase = entity->phase;
        if (phase == WARP_SHOT_FADE_IN) {
            tint = sprite->color.c.r;
            next_tint = tint + ((COLOR_NEUTRAL_LEVEL - tint) / entity->fade_ticks);
            sprite->color.c.r = next_tint;
            sprite->color.c.g = next_tint;
            sprite->color.c.b = next_tint;
            entity->fade_ticks--;
            if (entity->fade_ticks <= 0) {
                sprite->color.word = COLOR_NEUTRAL;
                entity->phase++;
            }
        } else if (phase >= WARP_SHOT_FADE_MOVING) {
            tint_out = sprite->color.c.r;
            next_tint_out = tint_out - (tint_out / entity->fade_ticks);
            sprite->color.c.r = next_tint_out;
            sprite->color.c.g = next_tint_out;
            sprite->color.c.b = next_tint_out;
            entity->fade_ticks--;
            if (entity->fade_ticks <= 0) {
                sprite->color.word = 0;
                NODE_MARK_REMOVE(entity);
                return;
            }
            if (entity->phase >= WARP_SHOT_FADE_STOPPED) {
                return;
            }
        }
        position->velocity_x.v = rcos(entity->heading) << 8;
        position->velocity_y.v = rsin(entity->heading) << 8;
        frame_index = sprite->frame_index;
        if (frame_index < 3) {
            s32 speed_x = position->velocity_x.v;

            speed_x -= speed_x >> (frame_index + 1);
            position->velocity_x.v = speed_x;
            position->velocity_y.v -= position->velocity_y.v >> (sprite->frame_index + 1);
        }
        position->z.v -= position->velocity_z.v;
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        sprite->angle_x = ANGLE_QUARTER_TURN;
        sprite->angle_z = (compute_planar_heading(0, 0, position->velocity_x.v >> 16, position->velocity_y.v >> 16) -
                           ANGLE_QUARTER_TURN);
        advance_animation_index_within_bounds(sprite, &entity->animation_step, entity->animation_start,
                                              entity->animation_end);
        copy_anim_entry_and_widen_fields(&entity->animation_state, sprite->frame_entry);
        if (sprite->flags & SPRITE_ANIM_ENDED) {
            sprite->frame_index = 0;
        }
        if (entity->tiles_left > 0) {
            entity->current_tile.parts.x = position->x.w.i / TILE_SIZE;
            tile_y = position->y.w.i / TILE_SIZE;
            entity->current_tile.parts.y = tile_y;
            if (entity->previous_tile.word != entity->current_tile.word) {
                if (is_position_blocked_or_without_floor(tile_center(entity->current_tile.parts.x),
                                                         tile_center(tile_y), position->z.w.i) != 0) {
                    entity->fade_ticks = 4;
                    entity->phase = WARP_SHOT_FADE_STOPPED;
                    return;
                }
                node = primary_actor_record;
                head = node;
                linked_node = node->creature.next_actor_header;
                node = NODE_BODY(linked_node);
                if (node != head) {
                    do {
                        other_sprite = NODE_HEADER(node)->sprite;
                        if (other_sprite->tile_x == entity->current_tile.parts.x) {
                            if (other_sprite->tile_y == entity->current_tile.parts.y) {
                                s32 dz = abs(node->creature.ground_height - position->z.w.i);

                                if (dz < ATTACK_HEIGHT_REACH) {
                                    /*
                                     * BUG: Gaia Shoot passes water flags 0xA instead of wind flags 0xC, so
                                     * damage affinity and the impact effect use water.
                                     * Found and documented by the Azure Dreams community
                                     * (adrando.com/guide/bugs.html).
                                     */
                                    apply_attack_power_and_element_effects(
                                        node, 0xC, warp_attack_option, ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                        entity->hit_direction << DIRECTION_SHIFT, warp_spell_caster, 2);
                                }
                            }
                        }
                        node = NODE_BODY(node->creature.next_actor_header);
                    } while (node != primary_actor_record);
                }
                saved_x = entity->current_tile.parts.x;
                saved_y = entity->current_tile.parts.y;
                tiles_left = --entity->tiles_left;
                entity->previous_tile.parts.x = saved_x;
                entity->previous_tile.parts.y = saved_y;
                if (tiles_left <= 0) {
                    entity->fade_ticks = 4;
                    entity->phase++;
                }
            }
        }
        create_waving_warp_trail_segment(position->x.w.i, position->y.w.i,
                                         position->z.w.i, entity->heading);
        create_fading_copy_effect(&entity->animation_state, position, sprite);
        return;
    } else {
        attached = WARP_PARENT(linked_node);
        if (attached->flags & NODE_REMOVE) {
            NODE_MARK_REMOVE(entity);
            return;
        }
        attached_position = attached->position;
        other_sprite = attached->sprite;
        position->x.w.i = attached_position->x.w.i;
        position->y.w.i = attached_position->y.w.i;
        position->z.w.i = attached_position->z.w.i;
        sprite->angle_x = other_sprite->angle_x;
        sprite->angle_y = other_sprite->angle_y;
        sprite->angle_z = other_sprite->angle_z;
        sprite->scale_x = other_sprite->scale_x;
        sprite->scale_y = other_sprite->scale_y;
        sprite->offset_x = other_sprite->offset_x;
        sprite->color.word = other_sprite->color.word;
        trigger_frame = warp_piece_effect_frames[entity->piece_index];
        linked_body = NODE_BODY(attached);
        if ((trigger_frame >= 0) && (other_sprite->frame_index == trigger_frame)) {
            PushMatrix();
            set_effect_gte_matrix(&entity->animation_state, position, sprite);
            zero_vec.vx = 0;
            zero_vec.vy = 0;
            zero_vec.vz = 0;
            RotTrans(&zero_vec, (VECTOR *)&position->velocity_x, &transform_flags);
            PopMatrix();
            warp_params.x.w.i = position->velocity_x.v;
            warp_params.y.w.i = position->velocity_y.v;
            warp_params.z.w.i = position->velocity_z.v;
            warp_params.velocity_x.v = rcos(linked_body->heading) * 0x10;
            warp_params.velocity_y.v = rsin(linked_body->heading) * 0x10;
            warp_params.velocity_z.v = 0;
            spawn_opposite_offset_effect(&warp_params, linked_body->heading);
        }
        set_animation_entry_address(sprite, other_sprite->frame_index);
        copy_anim_entry_and_widen_fields(&entity->animation_state, sprite->frame_entry);
    }
}

typedef struct Obj Obj;

/* Signed step of a heading given as twice its direction number (0 to 14). */
static __inline__ s16 dir_step(s16 *table, u16 offset) {
    return table[offset >> 1];
}

/* LinkedWarpProjectileBody.tiles_left limits projectile travel across distinct tiles. */
#define WARP_TILE_BUDGET 8 /* Start fading after this many tile changes or when an obstruction stops the shot */

/* warp_piece_link_parents selects the source node for a nonleading projectile piece. */
#define WARP_LINK_PREVIOUS 0 /* Follow the immediately preceding piece without marking the link */

/* Creates twelve linked sprite pieces at an offset from the given position and angle. */
ObjectNodeHeader *create_linked_sprite_pieces(s16 x, s16 y, s16 z, s16 heading) {
    ObjectNodeHeader *objects[WARP_PIECE_COUNT];
    s32 piece_index;
    s16 *x_offsets;
    SpriteFrameState *reference_sprite;
    SpriteFrameState *sprite;
    LinkedWarpProjectileBody *effect_state;
    ObjectPosition *position;
    u8 tile_x;
    u32 tile_y;
    u32 step_offset;
    s32 y_offset;
    u16 sprite_flags;

    if (has_enough_available_nodes(WARP_PIECE_COUNT) == 0) {
        return NULL;
    }

    piece_index = 0;
    x_offsets = dir_step_x;
    reference_sprite = &reference_tile_object;
    while (piece_index < WARP_PIECE_COUNT) {
        ObjectNodeHeader **list_head;

        if (piece_index != 0) {
            list_head = &objects[0]->next;
        } else {
            list_head = &scene_object_list_anchor.next;
        }
        objects[piece_index] = alloc_list_node(NODE_SPRITE, list_head);
        objects[piece_index]->update_callback = update_warp_projectile_and_water_hits;
        register_node(objects[piece_index], draw_linked_model_chain);

        step_offset = (heading >> 8) & DIR_STEP_BYTE_MASK;
        position = objects[piece_index]->position;
        position->x.w.i = x + (dir_step(x_offsets, step_offset) << 5);
        y_offset = dir_step(dir_step_y, step_offset) << 5;
        position->z.w.i = z;
        position->y.w.i = y + y_offset;

        sprite = objects[piece_index]->sprite;
        sprite->offset_x = ONE;
        sprite->scale_y = ONE;
        sprite->scale_x = ONE;
        sprite->source = &warp_piece_slots[piece_index];
        sprite_flags = sprite->flags;
        sprite->tpage_abr = BLEND_ADD;
        sprite->angle_x = ANGLE_QUARTER_TURN;
        sprite->angle_z = heading - ANGLE_QUARTER_TURN;
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);

        effect_state = NODE_BODY(objects[piece_index]);
        if (piece_index != 0) {
            if (warp_piece_link_parents[piece_index] != WARP_LINK_PREVIOUS) {
                effect_state->linked_node = WARP_MARKED_PARENT(objects[warp_piece_link_parents[piece_index] - 1]);
            } else {
                effect_state->linked_node = objects[piece_index - 1];
            }
        }

        effect_state->fade_ticks = 4;
        effect_state->animation_end = 15;
        effect_state->animation_step = 1;
        effect_state->heading = heading;
        effect_state->piece_index = piece_index;
        effect_state->tiles_left = WARP_TILE_BUDGET;
        tile_x = reference_sprite->tile_x;
        effect_state->current_tile.parts.x = tile_x;
        effect_state->previous_tile.parts.x = tile_x;
        tile_y = reference_sprite->tile_y;
        effect_state->current_tile.parts.y = tile_y;
        effect_state->previous_tile.parts.y = tile_y;
        piece_index++;
    }

    return objects[0];
}

/* Expands an animation entry into a matrix: the rotation is copied, the byte translation widened. */
void copy_anim_entry_and_widen_fields(MATRIX *dst, AnimEntry *src) {
    __builtin_memcpy(dst->m, src->m, sizeof(dst->m));
    dst->t[0] = src->t[0];
    dst->t[1] = src->t[1];
    dst->t[2] = src->t[2];
}

/* Selects the current frame, steps its index, and sets SPRITE_ANIM_ENDED only when the new index had to be clamped. */
void advance_animation_index_within_bounds(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index) {
    s16 step;
    s8 index;
    s32 initial_index = sprite->frame_index;
    LauncherAnimationSlot *source = sprite->source;

    sprite->frame_entry = &source->entries[initial_index];
    step = *index_step;
    if (step > 0) {
        sprite->frame_index++;
    } else if (step < 0) {
        sprite->frame_index--;
    }
    index = sprite->frame_index;
    if (index < (s16)min_index) {
        sprite->frame_index = min_index;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    if (index > (s16)max_index) {
        sprite->frame_index = max_index;
        sprite->flags |=
            SPRITE_ANIM_ENDED;
        return;
    }
    sprite->flags &= ~SPRITE_ANIM_ENDED;
}

/* Points the sprite's frame_entry at entry entry_index of its animation table. */
void set_animation_entry_address(SpriteFrameState *sprite, s16 entry_index) {
    LauncherAnimationSlot *slot = sprite->source;

    sprite->frame_entry = &slot->entries[entry_index];
}

/* Build and install a transform from position, rotation, and a base matrix. */
void set_effect_gte_matrix(MATRIX *base_matrix, ObjectPosition *position, SpriteFrameState *sprite) {
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    MATRIX matrix;

    scratch->translation.vx = position->x.w.i;
    scratch->translation.vy = position->y.w.i;
    scratch->translation.vz = position->z.w.i;
    ReadRotMatrix(&matrix);

    scratch->matrix_50.m[0][0] = scratch->matrix_50.m[1][1] =
        scratch->matrix_50.m[2][2] = ONE;
    scratch->matrix_50.m[0][1] = scratch->matrix_50.m[0][2] =
        scratch->matrix_50.m[1][0] = scratch->matrix_50.m[1][2] =
            scratch->matrix_50.m[2][0] = scratch->matrix_50.m[2][1] = 0;

    RotMatrixX(sprite->angle_x, &scratch->matrix_50);
    RotMatrixZ(sprite->angle_z, &scratch->matrix_50);
    RotMatrixY(sprite->angle_y, &scratch->matrix_50);
    TransMatrix(&scratch->matrix_50, &scratch->translation);
    CompMatrix(&scratch->matrix_50, base_matrix, &scratch->matrix_D0);
    SetTransMatrix(&scratch->matrix_D0);
    SetRotMatrix(&scratch->matrix_D0);
}

/* Fade RGB toward black and set flags when red falls below eight. */
void fade_warp_color_by_half(MATRIX *frame, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    (*warp_effect_counters)++;
    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 1);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 1);
    sprite->color.c.b = blue - (blue >> 1);
    if (sprite->color.c.r < 8) {
        NODE_MARK_REMOVE(frame);
    }
}

/* Draw each registered sprite with all twelve model slots. */
s32 draw_warp_pieces(MATRIX *frame, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;
    /* The setter receives the sprite for each piece. At the end of the group
     * the same cursor receives the next draw node. */
    void *sprite_or_link;
    LauncherAnimationSlot *slot_base = warp_piece_slots;
    LauncherAnimationSlot *slot;
    s32 slot_index;

    for (;;) {
        slot_index = 0;
        slot = slot_base;
        sprite_or_link = sprite;
        while (slot_index < WARP_PIECE_COUNT) {
            sprite->source = slot++;
            set_animation_entry_address(sprite_or_link, sprite->frame_index);
            slot_index++;
            copy_anim_entry_and_widen_fields(frame, sprite->frame_entry);
            transform_shade_and_queue_model_quads(frame, position, sprite, sprite->depth_bias);
            sprite_or_link = sprite;
        }

        sprite_or_link = NODE_HEADER(frame)->chain_next;
        if (sprite_or_link == NULL) {
            break;
        }
        next = sprite_or_link;
        frame = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
    return 0;
}

/* Creates an object and copies the supplied triplet, state fields, and 32-byte data block. */
ObjectNodeHeader *create_fading_copy_effect(MATRIX *source_frame, ObjectPosition *source_position,
                                            SpriteFrameState *source_sprite) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    void *frame; /* no type: the copy reads and writes unaligned words */

    object = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = fade_warp_color_by_half;
        register_node(object, draw_warp_pieces);
        position = object->position;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;
        sprite = object->sprite;
        sprite->scale_x = source_sprite->scale_x;
        sprite->scale_y = source_sprite->scale_y;
        sprite->offset_x = source_sprite->offset_x;
        sprite->angle_x = source_sprite->angle_x;
        sprite->angle_y = source_sprite->angle_y;
        sprite->angle_z = source_sprite->angle_z;
        sprite->color.word = source_sprite->color.word;
        sprite->flags = source_sprite->flags;
        sprite->frame_entry = source_sprite->frame_entry;
        sprite->source = source_sprite->source;
        sprite->tpage_abr = source_sprite->tpage_abr;
        sprite->frame_index = source_sprite->frame_index;
        frame = NODE_BODY(object);
        memcpy(frame, source_frame, sizeof(MATRIX));
    }
    return object;
}

/* Update two animated points, fade their intensity, and flag expiration. */
void animate_waving_point_pair_and_fade(WavingSegmentEffectBody *body, ObjectPosition *points,
                                        SpriteFrameState *sprite) {
    s32 phase_angle;
    s32 wave_phase;
    s32 backward_offset_x;
    s32 backward_offset_y;
    s32 radial_offset_x;
    s32 radial_offset_y;
    s32 start_wave_x;
    s32 start_wave_y;
    s32 direction_x;
    s32 direction_y;
    s32 end_wave_x;
    s32 end_wave_y;
    s32 backward_direction_x;
    s32 backward_direction_y;
    u8 intensity;

    wave_phase = body->wave_phase;
    phase_angle = (s16)(wave_phase << 6);
    (*warp_effect_counters)++;
    start_wave_x = rsin(phase_angle);
    points->x.v = (body->origin_x << 16) +
                  ((start_wave_x * rcos(body->angle + ANGLE_QUARTER_TURN) * body->wave_radius) >> 7);
    start_wave_y = rsin(phase_angle);
    points->y.v = (body->origin_y << 16) +
                  ((start_wave_y * rsin(body->angle + ANGLE_QUARTER_TURN) * body->wave_radius) >> 7);
    points->z.v = (body->origin_z << 16) +
                  ((rcos(phase_angle) * body->wave_radius) << 5);
    end_wave_x = rsin(phase_angle);
    direction_x = rcos(body->angle + ANGLE_QUARTER_TURN);
    backward_direction_x = rcos(body->angle + ANGLE_HALF_TURN);
    radial_offset_x = end_wave_x * direction_x;
    radial_offset_x *= body->wave_radius;
    backward_offset_x = backward_direction_x * body->segment_length;
    points->velocity_x.v = (body->origin_x << 16) +
                           (radial_offset_x >> 7) + (backward_offset_x << 6);
    end_wave_y = rsin(phase_angle);
    direction_y = rsin(body->angle + ANGLE_QUARTER_TURN);
    backward_direction_y = rsin(body->angle + ANGLE_HALF_TURN);
    radial_offset_y = end_wave_y * direction_y;
    radial_offset_y *= body->wave_radius;
    backward_offset_y = backward_direction_y * body->segment_length;
    points->velocity_y.v = (body->origin_y << 16) +
                           (radial_offset_y >> 7) + (backward_offset_y << 6);
    points->velocity_z.v = (body->origin_z << 16) +
                           ((rcos(phase_angle) * body->wave_radius) << 5);
    body->segment_length += 2;
    body->wave_phase++;
    intensity = sprite->color.c.g;
    sprite->color.c.g = intensity - (intensity >> 3);
    body->ticks_left--;
    if (body->ticks_left <= 0) {
        (NODE_HEADER(body)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    body->elapsed_ticks++;
}

/* Creates a waving line segment at a position, with a random wave phase and a life of 32 updates. */
ObjectNodeHeader *create_waving_warp_trail_segment(s16 x, s16 y, s16 z, s16 angle) {
    WavingSegmentEffectBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *render_state;

    effect = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = animate_waving_point_pair_and_fade;
        register_node(effect, draw_linked_segment_aligned_quads);
        position = effect->position;
        effect_state = NODE_BODY(effect);
        position->velocity_x.w.i = x;
        position->x.w.i = x;
        position->velocity_y.w.i = y;
        position->y.w.i = y;
        position->velocity_z.w.i = z;
        position->z.w.i = z;
        render_state = effect->sprite;
        render_state->scale_x = render_state->scale_y = ONE / 8;
        render_state->color.c.g = 0x20;
        render_state->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_state->source = &warp_sprite_entries;
        render_state->tpage_abr = BLEND_ADD;
        effect_state->ticks_left = 32;
        effect_state->wave_radius = 16;
        effect_state->angle = angle;
        effect_state->segment_length = 0x18;
        effect_state->wave_phase = rand();
        effect_state->origin_x = x;
        effect_state->origin_y = y;
        effect_state->origin_z = z;
    }
    return effect;
}

/* Fade the effect color and set flags when red falls below four. */
void fade_warp_color_by_quarter(TrailFadeBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    warp_effect_counters[0]++;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 2);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 2);
    sprite->color.c.b = blue - (blue >> 2);

    if (sprite->color.c.r < 4) {
        NODE_MARK_REMOVE(body);
    }
}

/* Spawns one fading trail sprite; or, without single_sprite, saves the first call's position and on the fourth builds
 * a curved trail of 16 sprites toward it. */
ObjectNodeHeader *spawn_warp_trail_sprites(s16 x, s16 y, s16 z, s16 angle, s16 single_sprite) {
    ObjectNodeHeader *node;
    TrailFadeBody *trail_body;
    ObjectPosition *coord;
    SpriteFrameState *sprite;
    s16 step_x;
    s16 step_y;
    s16 step_z;
    s16 trail_x;
    s16 trail_y;
    s16 trail_z;
    s32 trail_index;

    node = NULL;
    if (single_sprite != WARP_PATH_SAMPLE) {
        node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (node != NULL) {
            node->update_callback = fade_warp_color_by_quarter;
            register_node(node, project_sprite_chain);
            coord = node->position;
            coord->x.w.i = x;
            coord->y.w.i = y;
            coord->z.w.i = z;
            sprite = node->sprite;
            sprite->scale_x = sprite->scale_y = ONE / 4;
            sprite->source = warp_sprite_entries;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            trail_body = NODE_BODY(node);
            trail_body->initial_value = 16;
        }
    } else {
        if (warp_trail_spawn_counter == WARP_PATH_EMIT_SAMPLE) {
            step_x = (warp_motion_target.x - x) / 16;
            step_y = (warp_motion_target.y - y) / 16;
            step_z = (warp_motion_target.z - z) / 16;
            trail_x = x + step_x;
            trail_y = y + step_y;
            trail_z = z + step_z;
            for (trail_index = 0; trail_index < 16; trail_index++) {
                spawn_warp_trail_sprites(trail_x + ((rcos(angle) * rsin(trail_index << 7)) >> 21),
                                         trail_y + ((rsin(angle) * rsin(trail_index << 7)) >> 21),
                                         trail_z, angle, WARP_PATH_SPRITE);
                trail_x += step_x;
                trail_y += step_y;
                trail_z += step_z;
            }
        }
        if (warp_trail_spawn_counter == WARP_PATH_CAPTURE_SAMPLE) {
            warp_motion_target.x = x;
            warp_motion_target.y = y;
            warp_motion_target.z = z;
        }
        warp_trail_spawn_counter++;
    }
    return node;
}
