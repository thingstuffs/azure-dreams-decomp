#include "slus.h"
#include "engine/resource.h"
#include "shared/audio_commands.h"
/* Homing attack movement, linked visual copies, and particle creation. */
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/spell/snow_shoot.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/travel.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/effect/screen.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/effect/camera_follow.h"

#define HOMING_PART_COUNT 9
#define SNOW_PARTICLE_FRAME_MASK 7

void (*const snow_shoot_entry)(ImageTintTransitionBody *transition) = update_snow_shoot_spell;

/* spell.phase of the spell with the launcher. */
enum LauncherSpellPhase {
    LAUNCHER_SPELL_BEGIN = 0, /* load the image */
    LAUNCHER_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the launcher */
    LAUNCHER_SPELL_WAIT_IMAGE = 2, /* wait until the homing attack has faded out */
    LAUNCHER_SPELL_RESTORE = 3, /* bring the red and green of the view back */
    LAUNCHER_SPELL_FINISH = 4, /* wait until no part was updated, then remove */
};

/* homing_attack_pending holds the Snow Shoot transition until the attack fades. */
enum HomingAttackStatus {
    HOMING_ATTACK_FINISHED = 0, /* Let the screen transition restore the view tint */
    HOMING_ATTACK_PENDING = 1, /* Keep the screen dim until the leader finishes fading */
};

/* Runs Snow Shoot: after the release the view's red and green are dimmed for the homing attack, then
 * brought back. */
void update_snow_shoot_spell(ImageTintTransitionBody *transition) {
    GpuRectBuffer rect;
    s32 state_or_frames;
    u8 cast_variant;
    ActorRecord *caster;
    GameWork *game_work;
    PlayerRecord *player;
    ActorRecord *spell_caster;
    ActorRecord **caster_slot;

    game_work = &g_game_work;
    state_or_frames = transition->spell.phase;
    switch (state_or_frames) {
    case LAUNCHER_SPELL_BEGIN:
        rect.words[0] = RECT_WORD(928, 256);
        rect.words[1] = RECT_WORD(32, 64);
        decode_and_upload_image(tint_transition_image, &rect.rect);
        upload_vram_row_and_cache(tint_transition_vram_row, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
        homing_attack_pending = HOMING_ATTACK_PENDING;
        cast_variant = transition->spell.variant;
        player = (PlayerRecord *)primary_actor_record;
        snow_shoot_value_cleared_at_begin = 0;
        launcher_spell_variant = cast_variant;
        /* BYTES: Reading the caster through its slot keeps the load after launcher_spell_variant. */
        caster_slot = &transition->spell.caster;
        spell_caster = *caster_slot;
        player->trail_sprite_source = NULL;
        tint_transition_source = spell_caster;
        player->actor.tail.player.attack_spell_id = transition->spell.spell_id;
        clear_nonplayer_actor_node_flag(player);
        primary_actor_record->action_timer = 20;
        ((PlayerRecord *)primary_actor_record)->special_attack = PLAYER_ATTACK_SKIP_NORMAL;
        transition->spell.phase++;
    case LAUNCHER_SPELL_WAIT_RELEASE:
        if (!(*transition->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        caster = transition->spell.caster;
        transition->launcher = create_double_ellipse_sprite_effect(NODE_HEADER(caster)->position, caster);
        if (transition->launcher == NULL) {
            break;
        }
        transition->dimming = -1;
        transition->dim_frames = 32;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        transition->spell.phase++;
        break;
    case LAUNCHER_SPELL_WAIT_IMAGE:
        state_or_frames = 0x10;
        if (homing_attack_pending != HOMING_ATTACK_FINISHED) {
            break;
        }
        transition->restore_frames = state_or_frames;
        transition->spell.phase++;
        break;
    case LAUNCHER_SPELL_RESTORE:
        game_work->view.tint.parts.g +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.g) / transition->restore_frames;
        game_work->view.tint.parts.r +=
            (COLOR_NEUTRAL_LEVEL - game_work->view.tint.parts.r) / transition->restore_frames;
        transition->restore_frames--;
        if (transition->restore_frames > 0) {
            break;
        }
        game_work->view.tint.parts.r = game_work->view.tint.parts.g = COLOR_NEUTRAL_LEVEL;
        transition->spell.phase++;
        break;
    case LAUNCHER_SPELL_FINISH:
        if (launcher_part_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(transition);
    default:
        break;
    }
update_dimming:
    if (transition->dimming < 0) {
        game_work->view.tint.parts.g +=
            (0x20 - game_work->view.tint.parts.g) / transition->dim_frames;
        game_work->view.tint.parts.r +=
            (0x20 - game_work->view.tint.parts.r) / transition->dim_frames;
        transition->dim_frames--;
        if (transition->dim_frames <= 0) {
            transition->dimming = 0;
        }
    }
    launcher_part_updates = 0;
}
/* Values of EllipseEffectBody.state. */
enum SnowLauncherState {
    /* Find the owner's attachment point or offscreen offset, position the launcher and enable drawing */
    SNOW_LAUNCHER_ATTACH = 0,
    /* The launcher brightens, then tries to fire nine linked effects until it succeeds */
    SNOW_LAUNCHER_BRIGHTEN_AND_FIRE = 1,
    SNOW_LAUNCHER_FADE = 2, /* Dim the launcher until red reaches zero, then remove it */
};

/* Places the launcher on its owner, brightens it, spawns nine linked effects, then fades out. */
void update_nine_effect_launcher(EllipseEffectBody *launcher, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 state;
    SpriteFrameState *owner_sprite;
    ObjectPosition *origin;

    launcher_part_updates++;
    state = launcher->state;

    if (state == SNOW_LAUNCHER_ATTACH) {
        owner_sprite = launcher->owner->sprite;
        if (launcher->offset_ready == 0) {
            if (get_sprite_attachment_offset(owner_sprite->source, owner_sprite,
                                             &launcher->offset, 0) != NULL) {
                launcher->offset_ready = 1;
            } else if (owner_sprite->flags & SPRITE_OFFSCREEN) {
                launcher->offset_ready = 1;
                launcher->offset.vz = -64;
            }
            if (launcher->offset_ready == 0) {
                return;
            }
        }

        origin = launcher->owner->position;
        position->x.w.i = origin->x.w.i + launcher->offset.vx;
        position->y.w.i = origin->y.w.i + launcher->offset.vy;
        position->z.w.i = origin->z.w.i + launcher->offset.vz;
        register_node(NODE_HEADER(launcher), project_sprite_chain);
        launcher->state++;
        return;
    }

    if (state == SNOW_LAUNCHER_BRIGHTEN_AND_FIRE) {
        if (sprite->color.c.r < 0xC0) {
            sprite->color.word += 0x00202020U;
            return;
        }
        if (create_nine_linked_effects(position->x.w.i, position->y.w.i, position->z.w.i,
                                       tint_transition_source->creature.facing) != NULL) {
            launcher->state++;
        }
        return;
    }

    if (state == SNOW_LAUNCHER_FADE) {
        sprite->color.word += 0xFFFBFBFCU;
        if (sprite->color.c.r == 0) {
            NODE_MARK_REMOVE(launcher);
        }
    }
}

/* Draws two ellipse textures and creates the launcher at the given position, linked to its owner. */
EllipseEffectBody *create_double_ellipse_sprite_effect(ObjectPosition *source_position, ActorRecord *owner_body) {
    GpuRectBuffer rect;
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    EllipseEffectBody *effect;
    EllipseEffectBody *result;

    obj = alloc_flagged_object_node(NODE_SPRITE);
    if (obj != NULL) {
        rect.words[0] = RECT_WORD(832, 256);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&double_ellipse_first_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        rect.words[0] = RECT_WORD(832, 288);
        rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&launcher_second_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        position = obj->position;
        obj->update_callback = update_nine_effect_launcher;
        position->x.w.i = source_position->x.w.i;
        position->y.w.i = source_position->y.w.i;
        position->z.w.i = source_position->z.w.i;
        sprite = obj->sprite;
        sprite->source = &double_ellipse_effect_commands;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        effect = NODE_BODY(obj);
        effect->owner = NODE_HEADER(owner_body);
    }
    result = NULL;
    if (obj != NULL) {
        result = NODE_BODY(obj);
    }
    return result;
}

/* Advances an accelerating particle, fades its color, and eases its scale toward 0x400 until its
   countdown ends. */
void move_fade_and_shrink_effect(HomingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 next_x;
    u16 scale;
    u16 count_or_scale;
    u8 brightness;
    u8 faded_brightness;
    count_or_scale = launcher_part_updates + 1;
    next_x = position->x.v + position->velocity_x.v;
    launcher_part_updates = count_or_scale;
    position->x.v = next_x;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_z.v += WORLD_UNITS(3) / 4;
    advance_sprite_animation_and_textures(sprite);
    brightness = sprite->color.c.r;
    faded_brightness = brightness - (brightness / effect->remaining_ticks);
    sprite->color.c.r = faded_brightness;
    sprite->color.c.g = faded_brightness;
    sprite->color.c.b = faded_brightness;
    scale = sprite->scale_x;
    count_or_scale = scale + ((0x400 - scale) / effect->remaining_ticks);
    sprite->scale_x = count_or_scale;
    sprite->scale_y = count_or_scale;
    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates the requested number of gray particles with random velocities, animation frames, and lifetimes. */
void *spawn_random_motion_particles(s16 x, s16 y, s16 z, s16 heading, s16 count) {
    ObjectNodeHeader *particle = NULL;
    s16 base_angle = heading;
    s32 remaining = count;

    while (remaining > 0) {
        particle = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (particle != NULL) {
            s32 angle_offset;
            s32 move_angle;
            ObjectPosition *motion;
            SpriteFrameState *sprite;
            HomingEffectBody *body;

            particle->update_callback = move_fade_and_shrink_effect;
            register_node(particle, project_sprite_chain);
            motion = particle->position;
            motion->x.w.i = x;
            motion->y.w.i = y;
            motion->z.w.i = z + 16;

            angle_offset = (s16)((rand() & (ANGLE_HALF_TURN - 1)) - ANGLE_QUARTER_TURN);
            angle_offset -= ANGLE_HALF_TURN;
            move_angle = base_angle + angle_offset;
            motion->velocity_x.v = rcos(move_angle) << 6;
            motion->velocity_y.v = rsin(move_angle) << 6;
            motion->velocity_z.v =
                (rand() & 0x1FFFF) - 0x10000;

            sprite = particle->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->color.word = COLOR_NEUTRAL;
            select_record_entry_and_value(sprite, random_motion_particle_sprite_sources,
                                          rand() & SNOW_PARTICLE_FRAME_MASK);

            body = NODE_BODY(particle);
            body->remaining_ticks = (rand() & 7) + 16;
            body->heading = heading;
        }
        remaining--;
    }
    return particle;
}

/* Moves a particle with vertical acceleration, fades its grayscale color, and removes it when its
   lifetime expires. */
void update_effect_motion_and_color_fade(HomingEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 velocity_x;
    s32 velocity_y;
    u16 update_count;
    u8 brightness;
    u8 faded_brightness;

    update_count = launcher_part_updates;
    velocity_x = position->velocity_x.v;
    velocity_y = position->velocity_y.v;
    launcher_part_updates = update_count + 1;
    position->x.v += velocity_x;
    position->y.v += velocity_y;
    position->z.v += position->velocity_z.v;
    position->velocity_z.v += 0x2000;
    brightness = sprite->color.c.r;
    faded_brightness = brightness - (brightness >> 4);
    sprite->color.c.r = faded_brightness;
    sprite->color.c.g = faded_brightness;
    sprite->color.c.b = faded_brightness;
    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates up to 32 gray particles with velocities distributed around a ring oriented by the supplied
   angle. */
void *spawn_thirty_two_angled_particles(s16 x, s16 y, s16 z, s16 angle, s32 unused_context) {
    ObjectNodeHeader *particle;
    ObjectPosition *motion;
    SpriteFrameState *sprite;
    HomingEffectBody *body;
    s32 i;

    for (i = 0; i < 0x20; i++) {
        particle = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (particle != NULL) {
            particle->update_callback = update_effect_motion_and_color_fade;
            register_node(particle, project_sprite_chain);
            motion = particle->position;
            motion->x.w.i = x;
            motion->y.w.i = y;
            motion->z.w.i = z;
            motion->velocity_x.v = rcos(angle + ANGLE_QUARTER_TURN) * rcos(i << 7) >> 6;
            motion->velocity_y.v = rsin(angle + ANGLE_QUARTER_TURN) * rcos(i << 7) >> 6;
            motion->velocity_z.v = rsin(i << 7) << 6;
            sprite = particle->sprite;
            sprite->scale_x = sprite->scale_y = ONE / 4;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->source = &positioned_motion_sprite_data;
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            body = NODE_BODY(particle);
            body->remaining_ticks = 12;
            body->heading = angle;
        }
    }
    return particle;
}

/* Reduces each sprite color channel by a quarter and removes the effect when red falls below 4. */
void fade_effect_color_by_quarter(TrailFadeBody *effect_data, ObjectPosition *unused_position,
                                  SpriteFrameState *sprite) {
    u8 red;
    u8 green;
    u8 blue;

    launcher_part_updates++;

    red = sprite->color.c.r;
    green = sprite->color.c.g;
    sprite->color.c.r = red - (red >> 2);
    blue = sprite->color.c.b;
    sprite->color.c.g = green - (green >> 2);
    sprite->color.c.b = blue - (blue >> 2);

    if (sprite->color.c.r < 4) {
        NODE_MARK_REMOVE(effect_data);
    }
}

/* The spawn_actor argument of spawn_fading_sprite_or_curved_trail selects sampling or emission. */
enum SnowTrailMode {
    SNOW_TRAIL_SAMPLE = 0, /* Record a trail sample and request the curved row on the fourth call */
    SNOW_TRAIL_SPAWN = 1, /* Create a fading sprite at the supplied point on the curve */
};

/* Creates a fading sprite or samples positions and emits 16 sprites along a curved trail on the fourth
   call. */
ObjectNodeHeader *spawn_fading_sprite_or_curved_trail(s16 x, s16 y, s16 z, s16 angle, s16 single_sprite) {
    ObjectNodeHeader *node;
    TrailFadeBody *trail;
    ObjectPosition *coord;
    SpriteFrameState *sprite;
    s16 step_x;
    s16 step_y;
    s16 step_z;
    s16 path_x;
    s16 path_y;
    s16 path_z;
    s32 point_index;

    node = NULL;
    if (single_sprite != SNOW_TRAIL_SAMPLE) {
        node = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
        if (node != NULL) {
            node->update_callback = fade_effect_color_by_quarter;
            register_node(node, project_sprite_chain);
            coord = node->position;
            coord->x.w.i = x;
            coord->y.w.i = y;
            coord->z.w.i = z;
            sprite = node->sprite;
            sprite->scale_x = sprite->scale_y = ONE / 2;
            sprite->source = positioned_motion_sprite_data;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            trail = NODE_BODY(node);
            trail->initial_value = 16;
        }
    } else {
        if (curved_trail_sample_count == 3) {
            step_x = (curved_trail_position.x - x) / 16;
            step_y = (curved_trail_position.y - y) / 16;
            step_z = (curved_trail_position.z - z) / 16;
            path_x = x + step_x;
            path_y = y + step_y;
            path_z = z + step_z;
            for (point_index = 0; point_index < 16; point_index++) {
                spawn_fading_sprite_or_curved_trail(path_x + ((rcos(angle) * rsin(point_index << 7)) >> 21),
                                                    path_y + ((rsin(angle) * rsin(point_index << 7)) >> 21),
                                                    path_z, angle, SNOW_TRAIL_SPAWN);
                path_x += step_x;
                path_y += step_y;
                path_z += step_z;
            }
        }
        if (curved_trail_sample_count == 0) {
            curved_trail_position.x = x;
            curved_trail_position.y = y;
            curved_trail_position.z = z;
        }
        curved_trail_sample_count++;
    }
    return node;
}

/* LinkedHomingEffectBody.phase of the first part; the others follow it. */
enum LinkedHomingPhase {
    LINKED_HOMING_BEGIN = 0,
    LINKED_HOMING_APPROACH = 1, /* to a point four tiles behind the player and four to the side */
    LINKED_HOMING_MEET = 2, /* closer, to the point that the sprite frame gives */
    LINKED_HOMING_FLASH = 3, /* one flash there */
    LINKED_HOMING_TRAIL = 4, /* a curved trail back to the first point taken, while it flies on ahead and down */
    LINKED_HOMING_CROSS_TILES = 5, /* strikes the actors on each of the first three new tiles */
    LINKED_HOMING_HUNT = 6, /* flies to one actor after the other */
    LINKED_HOMING_FADE = 0x10, /* when no unstruck actor is found near the player */
};

enum SnowLaunchPoint {
    HOMING_BEHIND_PLAYER,
    HOMING_AT_PLAYER
};

enum HomingFlight {
    HOMING_PREVIOUS_POINT = 1,
    HOMING_LAUNCH_HEIGHT = 80,
    HOMING_HEIGHT_TICKS = 16,
    HOMING_TURN_STEP = 0x80,
    HOMING_SPEED_SHIFT = 8,
    HOMING_HOLD_TICKS = 2,
    HOMING_REACH = TILE_SIZE / 2,
    HOMING_TRAIL_TICKS = 4,
    HOMING_FALL_STEP = 22,
    HOMING_TILE_COUNT = 3,
    HOMING_HEIGHT_LIMIT = 128,
    HOMING_WAIT_MIN = 16,
    HOMING_WAIT_MASK = 31,
    HOMING_TARGET_HEIGHT = 64,
    HOMING_FIRST_AIM_TICKS = 60,
    HOMING_REAIM_TICKS = 30
};

enum HomingImpact {
    HOMING_POWER = 12,
    HOMING_ELEMENTS = ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
    HOMING_HIT_KIND = 2
};

enum HomingAppearance {
    HOMING_PITCH_PER_Z_VELOCITY = 4,
    HOMING_COPY_PITCH_PER_UNIT = 10,
    HOMING_BRIGHTEN_STEP = 8,
    HOMING_FADE_TICKS = 8,
    HOMING_FADE_CLEARANCE = 16
};

/* Save the two newest pre-move points for any copies that trail this part. */
static __inline__ ObjectNodeHeader *save_position_and_get_parent(LinkedHomingEffectBody *effect,
                                                                 ObjectPosition *motion) {
    s32 history_index;
    ObjectNodeHeader *parent_link;

    /* BYTES: a direct copy gives the same history but loses the loop branch. */
    for (history_index = HOMING_PREVIOUS_POINT - 1; history_index >= 0; history_index--) {
        effect->history[history_index + 1] = effect->history[history_index];
    }
    parent_link = effect->parent_link;
    effect->history[0].x = motion->x.w.i;
    effect->history[0].y = motion->y.w.i;
    effect->history[0].z = motion->z.w.i;
    return parent_link;
}

/* Only the first point adds four tiles backward and four to the side.
 * The lookup can leave the previous point intact. Both calls still add the player coordinates. */
static __inline__ void set_snow_launch_point(LinkedHomingEffectBody *effect, enum SnowLaunchPoint point) {
    get_sprite_attachment_offset(
        actor_direction_sprites[VIEW_DIRECTION(dungeon_player_actor->actor.creature.facing)],
        &reference_tile_object, &effect->target_position, 0);
    if (point == HOMING_BEHIND_PLAYER) {
        effect->target_position.vx += view_reference_entity.x.w.i -
                                      (rcos(dungeon_player_actor->actor.creature.facing) >> 4) +
                                      (rcos(dungeon_player_actor->actor.creature.facing - ANGLE_QUARTER_TURN) >> 4);
        effect->target_position.vy += view_reference_entity.y.w.i -
                                      (rsin(dungeon_player_actor->actor.creature.facing) >> 4) +
                                      (rsin(dungeon_player_actor->actor.creature.facing - ANGLE_QUARTER_TURN) >> 4);
    } else {
        effect->target_position.vx += view_reference_entity.x.w.i;
        effect->target_position.vy += view_reference_entity.y.w.i;
    }
    effect->target_position.vz += dungeon_player_actor->actor.creature.ground_height - HOMING_LAUNCH_HEIGHT;
}

static __inline__ void advance_homing_motion(ObjectPosition *motion) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
}

static __inline__ void set_homing_velocity_xy(LinkedHomingEffectBody *effect, ObjectPosition *motion) {
    motion->velocity_x.v = rcos((s16)effect->heading) << HOMING_SPEED_SHIFT;
    motion->velocity_y.v = rsin((s16)effect->heading) << HOMING_SPEED_SHIFT;
}

static __inline__ s32 homing_heading_to(ObjectPosition *motion, s16 x, s16 y) {
    return (s16)compute_planar_heading(motion->x.w.i, motion->y.w.i, x, y);
}

/* Bit 11 is the sign bit of a 12-bit angle. Extend it through the stored halfword. */
static __inline__ void sign_extend_homing_heading(LinkedHomingEffectBody *effect) {
    if (effect->heading & ANGLE_HALF_TURN) {
        effect->heading |= FACING_SIGN_BITS;
    } else {
        effect->heading &= ANGLE_HALF_TURN - 1;
    }
}

static __inline__ s32 signed_homing_angle(s32 angle) {
    return (angle & ANGLE_HALF_TURN) ? angle | -ANGLE_HALF_TURN : angle & (ANGLE_HALF_TURN - 1);
}

/* Across the wrap, shift the heading by a full turn before taking a turn step. */
static __inline__ void align_homing_heading(LinkedHomingEffectBody *effect, s32 aim_angle) {
    if (__builtin_abs((s16)effect->heading - aim_angle) > ANGLE_HALF_TURN) {
        effect->heading = (aim_angle & ~ANGLE_MASK) | (effect->heading & ANGLE_MASK);
    }
}

/* The launcher chose the turn direction once. Snap when the aim is within one step. */
static __inline__ void turn_homing_effect(LinkedHomingEffectBody *effect, s32 aim_angle) {
    s32 heading = (s16)effect->heading;

    if (__builtin_abs(aim_angle - heading) > HOMING_TURN_STEP) {
        effect->heading = effect->turn_direction != 0 ? heading + HOMING_TURN_STEP : heading - HOMING_TURN_STEP;
    } else {
        effect->heading = aim_angle;
    }
}

/* Both launch points share the height timer started at the first point. */
static __inline__ void steer_to_launch_point(LinkedHomingEffectBody *effect,
                                             ObjectPosition *motion, s32 aim_angle) {
    align_homing_heading(effect, aim_angle);
    turn_homing_effect(effect, aim_angle);
    set_homing_velocity_xy(effect, motion);
    effect->timer--;
    if (effect->timer <= 0) {
        motion->z.w.i = effect->target_position.vz;
        effect->timer = 0;
        motion->velocity_z.v = 0;
    }
}

/* Request a flash on the first usable sample. The fourth sample requests the curve. */
static __inline__ void sample_homing_trail(LinkedHomingEffectBody *effect) {
    SVECTOR emit_offset;

    if (get_sprite_attachment_offset(reference_tile_object.source,
                                     &reference_tile_object, &emit_offset, 0) != NULL) {
        if (effect->phase == LINKED_HOMING_FLASH) {
            spawn_blinking_sprite_flash(view_reference_entity.x.w.i + emit_offset.vx,
                                        view_reference_entity.y.w.i + emit_offset.vy,
                                        view_reference_entity.z.w.i + emit_offset.vz);
            effect->phase++;
        }
        spawn_fading_sprite_or_curved_trail(view_reference_entity.x.w.i + emit_offset.vx,
                                            view_reference_entity.y.w.i + emit_offset.vy,
                                            view_reference_entity.z.w.i + emit_offset.vz,
                                            dungeon_player_actor->actor.creature.facing, SNOW_TRAIL_SAMPLE);
    }
}

/* The mark excludes this actor from subsequent crossings and the hunt. */
static __inline__ void scatter_snow_and_mark_hit(LinkedHomingEffectBody *effect,
                                                 ObjectNodeHeader *hit_node, ObjectPosition *position) {
    /* The spawner ignores its last argument, but rand() still advances the sequence. */
    spawn_thirty_two_angled_particles(position->x.w.i, position->y.w.i, position->z.w.i,
                                      effect->heading, (rand() & 3) | 4);
    hit_node->flags |= NODE_EFFECT_STRUCK;
}

/* Each search waits 16 to 47 ticks. */
static __inline__ s32 homing_wait_ticks(void) {
    return (rand() & HOMING_WAIT_MASK) + HOMING_WAIT_MIN;
}

/* Once the height timer expires, phase_counter drives a 32-tick bob. */
static __inline__ void track_target_height(LinkedHomingEffectBody *effect, ObjectPosition *motion,
                                           ObjectPosition *target_position) {
    if (effect->timer != 0) {
        effect->timer--;
        if (effect->timer == 0) {
            motion->z.w.i = target_position->z.w.i - HOMING_TARGET_HEIGHT;
            motion->velocity_z.v = 0;
            effect->phase_counter = 0;
        }
    } else {
        effect->phase_counter++;
        motion->velocity_z.w.i = rsin(effect->phase_counter << 7) >> 9;
    }
}

static __inline__ s32 fade_snow_channel(s32 level, s32 ticks_left) {
    return level - level / ticks_left;
}

/* LinkedHomingEffectBody.frame_step sets the direction of animation. */
enum HomingFrameStep {
    HOMING_FRAME_BACKWARD = -1, /* Step back toward the first frame after reaching the last */
    HOMING_FRAME_FORWARD = 1, /* Advance toward the last animation frame */
};

/* The matrix uses the frame before the step. The particle count uses the new index. */
static __inline__ void animate_leader_and_emit_particles(LinkedHomingEffectBody *effect,
                                                         ObjectPosition *position, SpriteFrameState *sprite) {
    step_and_clamp_entry_index(sprite, &effect->frame_step, effect->min_frame, effect->max_frame);
    copy_anim_entry_and_widen_fields(&effect->frame, sprite->frame_entry);
    if (sprite->frame_index == effect->max_frame) {
        effect->frame_step = HOMING_FRAME_BACKWARD;
    } else if (sprite->frame_index == effect->min_frame) {
        effect->frame_step = HOMING_FRAME_FORWARD;
    }
    spawn_random_motion_particles(position->x.w.i, position->y.w.i, position->z.w.i,
                                  effect->heading, homing_effect_frame_particle_counts[sprite->frame_index]);
}

/* Animated copies use the parent's index in their own frame table. */
static __inline__ void inherit_homing_appearance(LinkedHomingEffectBody *effect, SpriteFrameState *visual,
                                                 SpriteFrameState *parent_sprite) {
    visual->scale_x = parent_sprite->scale_x;
    visual->scale_y = parent_sprite->scale_y;
    visual->offset_x = parent_sprite->offset_x;
    visual->color.word = parent_sprite->color.word;
    if (linked_homing_part_animated_flags[effect->part_index] != 0) {
        set_animation_entry_address(visual, parent_sprite->frame_index);
        copy_anim_entry_and_widen_fields(&effect->frame, visual->frame_entry);
    }
}

static __inline__ s32 within_homing_reach_on_axis(s32 position, s32 target) {
    return __builtin_abs(position - target) < HOMING_REACH;
}

/* Hits keep this direction even when the hunt turns. */
static __inline__ void release_player_and_start_snow_trail(LinkedHomingEffectBody *effect) {
    effect->timer = HOMING_TRAIL_TICKS;
    effect->phase++;
    primary_actor_record->action_timer = 0;
    effect->heading = dungeon_player_actor->actor.creature.facing;
    curved_trail_sample_count = 0;
    effect->attack_direction = FACING_DIRECTION(dungeon_player_actor->actor.creature.facing);
}

/* Descent lasts four ticks even if an attachment sample is missing. */
static __inline__ s32 descend_and_sample_snow_trail(LinkedHomingEffectBody *effect, ObjectPosition *motion) {
    sample_homing_trail(effect);
    set_homing_velocity_xy(effect, motion);
    /* Positive Z points down. */
    motion->velocity_z.w.i = HOMING_FALL_STEP;
    advance_homing_motion(motion);
    if (motion->z.w.i > dungeon_player_actor->actor.creature.ground_height) {
        motion->z.w.i = dungeon_player_actor->actor.creature.ground_height;
    }
    return --effect->timer;
}

static __inline__ void steer_toward_hunted_actor(LinkedHomingEffectBody *effect, ObjectPosition *motion,
                                                 ObjectPosition *target_position, s32 aim_angle) {
    /* Force alignment periodically even if the fixed turn keeps missing. */
    if (--effect->aim_timer <= 0) {
        effect->aim_timer = HOMING_REAIM_TICKS;
        effect->heading = aim_angle;
    }
    turn_homing_effect(effect, aim_angle);
    track_target_height(effect, motion, target_position);
}

/* When aligned, add half the planar velocity even on the tick that clears the target. */
static __inline__ void set_pursuit_velocity(LinkedHomingEffectBody *effect, ObjectPosition *motion,
                                            s32 aim_angle) {
    set_homing_velocity_xy(effect, motion);
    if ((s16)effect->heading == aim_angle) {
        motion->velocity_x.v += motion->velocity_x.v >> 1;
        motion->velocity_y.v += motion->velocity_y.v >> 1;
    }
}

/* Drift while dimming all three channels over the remaining fade ticks. */
static __inline__ s32 drift_and_fade_snow(LinkedHomingEffectBody *effect, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    position->velocity_x.v -= position->velocity_x.v >> 3;
    position->velocity_y.v -= position->velocity_y.v >> 3;
    if ((effect->fade_height - HOMING_FADE_CLEARANCE) < position->z.w.i) {
        position->z.w.i = effect->fade_height - HOMING_FADE_CLEARANCE;
    }
    advance_homing_motion(position);
    sprite->color.c.r = fade_snow_channel(sprite->color.c.r, effect->phase_counter);
    sprite->color.c.g = fade_snow_channel(sprite->color.c.g, effect->phase_counter);
    sprite->color.c.b = fade_snow_channel(sprite->color.c.b, effect->phase_counter);
    return --effect->phase_counter;
}

/* Aim above the actor. The height adjustment and the first forced turn have separate timers. */
static __inline__ void begin_snow_pursuit(LinkedHomingEffectBody *effect, ObjectPosition *motion,
                                          ObjectPosition *target_position) {
    s32 current_z_plus_clearance;

    effect->timer = HOMING_HEIGHT_TICKS;
    current_z_plus_clearance = motion->z.w.i + HOMING_TARGET_HEIGHT;
    motion->velocity_z.v =
        WORLD_UNITS(target_position->z.w.i - current_z_plus_clearance) / effect->timer;
    effect->aim_timer = HOMING_FIRST_AIM_TICKS;
}

/* Update one of Snow Shoot's nine parts. The leader meets the player, sweeps
 * three tile crossings, then hunts one actor at a time. Copies follow their
 * parent's live pose or take its older saved position. */
void update_homing_attack_and_copies(LinkedHomingEffectBody *effect,
                                     ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *parent_link;
    s32 aim_or_pitch; /* BYTES: Separate aim and pitch locals compile to other code. */
    /* Of the actor aimed at, or of a copy's parent. */
    SpriteFrameState *other_sprite;   /* BYTES: A pointer of its own for the parent compiles to other code. */
    ObjectPosition *other_position; /* BYTES: A pointer of its own for the parent compiles to other code. */

    /* Even a fading part counts toward the spell's wait for a quiet tick. */
    launcher_part_updates++;
    parent_link = save_position_and_get_parent(effect, position);
    if (parent_link == NULL) {
        ObjectNodeHeader *hit_node;
        s32 step;
        s32 scale;
        s32 red;

        switch (effect->phase) {
        case LINKED_HOMING_BEGIN:
            /* Both legs share one height timer. The first point is behind and to the side. */
            set_snow_launch_point(effect, HOMING_BEHIND_PLAYER);
            effect->timer = HOMING_HEIGHT_TICKS;
            position->velocity_z.v =
                WORLD_UNITS(effect->target_position.vz - position->z.w.i) / effect->timer;
            effect->phase++;
            /* Fall through to move on the first tick. */

        case LINKED_HOMING_APPROACH:
            aim_or_pitch = homing_heading_to(position,
                                             effect->target_position.vx, effect->target_position.vy);
            sign_extend_homing_heading(effect);
            aim_or_pitch = signed_homing_angle(aim_or_pitch);
            steer_to_launch_point(effect, position, aim_or_pitch);
            primary_actor_record->action_timer = HOMING_HOLD_TICKS;
            advance_homing_motion(position);
            if (__builtin_abs(position->x.w.i - effect->target_position.vx) >= TILE_SIZE ||
                __builtin_abs(position->y.w.i - effect->target_position.vy) >= TILE_SIZE ||
                __builtin_abs(position->z.w.i - effect->target_position.vz) >= TILE_SIZE) {
                break;
            }

            /* The player waits for this count to reach zero before the attack leap. */
            set_snow_launch_point(effect, HOMING_AT_PLAYER);
            primary_actor_record->action_data.halves.high--;
            effect->phase++;
            break;

        case LINKED_HOMING_MEET:
            aim_or_pitch = homing_heading_to(position,
                                             effect->target_position.vx, effect->target_position.vy);
            sign_extend_homing_heading(effect);
            aim_or_pitch = signed_homing_angle(aim_or_pitch);
            steer_to_launch_point(effect, position, aim_or_pitch);
            advance_homing_motion(position);
            primary_actor_record->action_timer = HOMING_HOLD_TICKS;
            if (!within_homing_reach_on_axis(position->x.w.i, effect->target_position.vx) ||
                !within_homing_reach_on_axis(position->y.w.i, effect->target_position.vy)) {
                break;
            }

            release_player_and_start_snow_trail(effect);
            break;

        case LINKED_HOMING_FLASH:
        case LINKED_HOMING_TRAIL:
            if (descend_and_sample_snow_trail(effect, position) > 0) {
                break;
            }

            /* The player's tile is the starting point for the three crossings. */
            effect->previous_tile_x = effect->tile_x = reference_tile_object.tile_x;
            effect->previous_tile_y = effect->tile_y = reference_tile_object.tile_y;
            effect->phase = LINKED_HOMING_CROSS_TILES;
            effect->tiles_left = HOMING_TILE_COUNT;
            effect->timer = 0;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            break;

        case LINKED_HOMING_CROSS_TILES: {
            ActorRecord *actor;

            set_homing_velocity_xy(effect, position);
            position->velocity_z.v = 0;
            advance_homing_motion(position);
            effect->tile_x = position->x.w.i / TILE_SIZE;
            effect->tile_y = position->y.w.i / TILE_SIZE;
            if (effect->previous_tile_x == effect->tile_x &&
                effect->previous_tile_y == effect->tile_y) {
                break;
            }

            /* Strike every unmarked occupant within the height limit, skipping the player. */
            actor = primary_actor_record;
            for (actor = NODE_BODY(actor->creature.next_actor_header);
                 actor != primary_actor_record;
                 actor = NODE_BODY(actor->creature.next_actor_header)) {
                other_sprite = NODE_HEADER(actor)->sprite;
                if (other_sprite->tile_x != effect->tile_x ||
                    other_sprite->tile_y != effect->tile_y) {
                    continue;
                }
                hit_node = NODE_HEADER(actor);
                if (__builtin_abs(actor->creature.ground_height - position->z.w.i) >= HOMING_HEIGHT_LIMIT ||
                    (hit_node->flags & NODE_EFFECT_STRUCK)) {
                    continue;
                }
                apply_attack_power_and_element_effects(actor, HOMING_POWER, launcher_spell_variant,
                                                       HOMING_ELEMENTS, effect->attack_direction << DIRECTION_SHIFT,
                                                       tint_transition_source, HOMING_HIT_KIND);
                other_position = NODE_HEADER(actor)->position;
                scatter_snow_and_mark_hit(effect, hit_node, other_position);
            }

            /* An empty tile still uses up a crossing. */
            effect->previous_tile_x = effect->tile_x;
            effect->previous_tile_y = effect->tile_y;
            if (--effect->tiles_left > 0) {
                break;
            }
            effect->phase_counter = homing_wait_ticks();
            effect->target = NULL;
            effect->phase++;
            break;
        }

        case LINKED_HOMING_HUNT:
            /* phase_counter times the wait between targets and the bob during pursuit. */
            if (effect->target != NULL) {
                other_position = NODE_HEADER(effect->target)->position;
                aim_or_pitch = homing_heading_to(position,
                                                 other_position->x.w.i, other_position->y.w.i);
                sign_extend_homing_heading(effect);
                aim_or_pitch = signed_homing_angle(aim_or_pitch);
                align_homing_heading(effect, aim_or_pitch);
                steer_toward_hunted_actor(effect, position, other_position, aim_or_pitch);

                /* Test contact before the move, regardless of height. */
                if (within_homing_reach_on_axis(position->x.w.i, other_position->x.w.i) &&
                    within_homing_reach_on_axis(position->y.w.i, other_position->y.w.i)) {
                    hit_node = NODE_HEADER(effect->target);
                    apply_attack_power_and_element_effects(effect->target, HOMING_POWER, launcher_spell_variant,
                                                           HOMING_ELEMENTS, effect->attack_direction << DIRECTION_SHIFT,
                                                           tint_transition_source, HOMING_HIT_KIND);
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                    scatter_snow_and_mark_hit(effect, hit_node, other_position);
                    effect->target = NULL;
                    effect->phase_counter = homing_wait_ticks();
                }
                set_pursuit_velocity(effect, position, aim_or_pitch);
            } else {
                /* Circle between searches. A failed search still gets one move before fading. */
                position->velocity_z.v = 0;
                if (--effect->phase_counter <= 0) {
                    /* Take the first eligible unmarked actor in the player's room.
                     * Outside a room, search within three tiles of the player on each axis. */
                    effect->target = find_eligible_nearby_entity(&reference_tile_object);
                    if (effect->target == NULL) {
                        effect->phase = LINKED_HOMING_FADE;
                        effect->phase_counter = HOMING_FADE_TICKS;
                    } else {
                        other_position = NODE_HEADER(effect->target)->position;
                        begin_snow_pursuit(effect, position, other_position);
                    }
                } else {
                    effect->heading += HOMING_TURN_STEP;
                }
                set_homing_velocity_xy(effect, position);
            }
            advance_homing_motion(position);
            break;

        case LINKED_HOMING_FADE:
            /* Skip camera tracking, animation and particle emission throughout the fade. */
            if (drift_and_fade_snow(effect, position, sprite) > 0) {
                return;
            }
            /* Let update_snow_shoot_spell restore the view tint. */
            homing_attack_pending = HOMING_ATTACK_FINISHED;
            /* BYTES: Removal without the block has the same effect but duplicates the stores. */
            do {
                NODE_MARK_REMOVE(effect);
                return;
            } while (0);
        }

        /* Face along the velocity, grow toward double scale and brighten toward neutral. */
        sprite->angle_z =
            compute_planar_heading(0, 0, position->velocity_x.w.i, position->velocity_y.w.i) - ANGLE_QUARTER_TURN;
        /* BYTES: separate speed, pitch and growth give the same pose but reorder the loads. */
        step = position->velocity_z.w.i;
        scale = sprite->scale_x;
        red = sprite->color.c.r;
        aim_or_pitch = step * HOMING_PITCH_PER_Z_VELOCITY;
        step = aim_or_pitch + ANGLE_QUARTER_TURN;
        sprite->angle_x = step;

        step = (ONE * 2 - scale) >> 2;
        scale += step;
        red += HOMING_BRIGHTEN_STEP;
        sprite->color.c.r = red;
        sprite->scale_y = sprite->offset_x = sprite->scale_x = scale;

        if ((u8)red > COLOR_NEUTRAL_LEVEL) {
            sprite->color.word = COLOR_NEUTRAL;
        } else {
            sprite->color.c.g += HOMING_BRIGHTEN_STEP;
            sprite->color.c.b += HOMING_BRIGHTEN_STEP;
        }
        set_camera_track_target(NODE_HEADER(effect), position,
                                CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
        animate_leader_and_emit_particles(effect, position, sprite);
    } else {
        ObjectNodeHeader *parent_node = HOMING_PARENT(parent_link);

        if (parent_node->flags & NODE_REMOVE) {
            NODE_MARK_REMOVE(effect);
            return;
        }

        other_sprite = parent_node->sprite;
        other_position = parent_node->position;
        if (HOMING_FOLLOWS_HISTORY(parent_link)) {
            LinkedHomingEffectBody *parent_body;

            /* Aim at the live parent, then move to its older saved position. */
            parent_body = NODE_BODY(parent_node);
            sprite->angle_z =
                compute_planar_heading(position->x.w.i, position->y.w.i, other_position->x.w.i, other_position->y.w.i) -
                ANGLE_QUARTER_TURN;
            aim_or_pitch = (other_position->z.w.i - position->z.w.i) * HOMING_COPY_PITCH_PER_UNIT;
            sprite->angle_x = aim_or_pitch + ANGLE_QUARTER_TURN;
            sprite->flags = other_sprite->flags;
            position->x.w.i = parent_body->history[HOMING_PREVIOUS_POINT].x;
            position->y.w.i = parent_body->history[HOMING_PREVIOUS_POINT].y;
            position->z.w.i = parent_body->history[HOMING_PREVIOUS_POINT].z;
        } else {
            /* A live copy takes its parent's integer coordinates and all three rotations. */
            position->x.w.i = other_position->x.w.i;
            position->y.w.i = other_position->y.w.i;
            position->z.w.i = other_position->z.w.i;
            sprite->angle_x = other_sprite->angle_x;
            sprite->angle_y = other_sprite->angle_y;
            sprite->angle_z = other_sprite->angle_z;
            sprite->flags = other_sprite->flags;
        }
        inherit_homing_appearance(effect, sprite, other_sprite);
    }

    /* The per-part count skips fading leaders and copies marked for removal. */
    effect->update_count++;
}

/* LinkedHomingEffectBody.max_frame caps the animation according to the part table. */
enum HomingFrameLimit {
    HOMING_STATIC_FRAME = 0, /* Keep an unanimated part on the first frame */
    HOMING_LAST_ANIMATED_FRAME = 0xF, /* Allow an animated part to play through its final frame */
};

/* Creates the nine linked parts of the homing attack, each with an animation slot and a position history; every
   part after the first gets a link to its parent. */
void *create_nine_linked_effects(s32 x, s32 y, s32 z, s32 angle) {
    ObjectNodeHeader *objects[HOMING_PART_COUNT];
    s32 spawn_angle = angle;
    u16 spawn_x = x;
    u16 spawn_y = y;
    u16 spawn_z = z;
    ObjectPosition *pos;
    SpriteFrameState *part;
    LinkedHomingEffectBody *entity;
    LinkedHomingEffectBody *prev_entity = NULL;
    s32 object_index;
    s32 history_index;
    s32 target_angle;
    s32 heading_delta;
    s32 angle_bits;
    s32 signed_target;

    if (has_enough_available_nodes(HOMING_PART_COUNT) == 0) {
        return prev_entity;
    }

    for (object_index = 0; object_index < HOMING_PART_COUNT; object_index++) {
        objects[object_index] = alloc_list_node(NODE_SPRITE, object_index != 0 ? &objects[object_index - 1]->next
                                                                               : &scene_object_list_anchor.next);
        objects[object_index]->update_callback = update_homing_attack_and_copies;
        register_node(objects[object_index], draw_linked_model_chain);

        pos = objects[object_index]->position;
        pos->x.w.i = spawn_x;
        pos->y.w.i = spawn_y;
        pos->z.w.i = spawn_z;

        part = objects[object_index]->sprite;
        part->angle_x = ANGLE_QUARTER_TURN;
        part->angle_z = spawn_angle - ANGLE_QUARTER_TURN;
        part->source = &linked_homing_part_animation_slots[object_index];
        part->tpage_abr = BLEND_ADD_QUARTER;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        entity = NODE_BODY(objects[object_index]);
        if (object_index != 0) {
            if (linked_homing_part_parent_indices[object_index] != 0) {
                entity->parent_link = HOMING_LIVE_PARENT(objects[linked_homing_part_parent_indices[object_index] - 1]);
            } else {
                entity->parent_link = objects[object_index - 1];
            }
        }

        entity->timer = 16;
        entity->heading = spawn_angle + ANGLE_QUARTER_TURN;
        entity->attack_direction = FACING_DIRECTION((u32)spawn_angle);
        entity->min_frame = 0;
        entity->max_frame =
            linked_homing_part_animated_flags[object_index] != 0 ? HOMING_LAST_ANIMATED_FRAME : HOMING_STATIC_FRAME;
        entity->frame_step = HOMING_FRAME_FORWARD;
        entity->part_index = object_index;

        if (prev_entity != NULL) {
            prev_entity->next_part = objects[object_index];
        }

        target_angle = compute_planar_heading(pos->x.w.i, pos->y.w.i,
                                              view_reference_entity.x.w.i,
                                              view_reference_entity.y.w.i);

        entity->heading = (entity->heading & ANGLE_HALF_TURN) ? (entity->heading | FACING_SIGN_BITS)
                                                              : (entity->heading & (ANGLE_HALF_TURN - 1));
        target_angle = (target_angle & ANGLE_HALF_TURN) ? (target_angle | FACING_SIGN_BITS)
                                                        : (target_angle & (ANGLE_HALF_TURN - 1));
        angle_bits = target_angle << 16;
        signed_target = angle_bits >> 16;
        heading_delta = (s16)entity->heading - signed_target;
        angle_bits = entity->heading;
        if (heading_delta < 0) {
            heading_delta = -heading_delta;
        }
        if (heading_delta > ANGLE_HALF_TURN) {
            entity->heading = (target_angle & ~ANGLE_MASK) | (angle_bits & ANGLE_MASK);
        }
        entity->turn_direction = (s16)entity->heading < signed_target;

        for (history_index = 7; history_index >= 0; history_index--) {
            entity->history[history_index].x = pos->x.w.i;
            entity->history[history_index].y = pos->y.w.i;
            entity->history[history_index].z = pos->z.w.i;
        }

        select_sprite_entry_and_clear_flags(part, 0);
        copy_anim_entry_and_widen_fields(&entity->frame, part->frame_entry);
        prev_entity = entity;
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

/* Points the sprite at the given entry of its animation table and resets its tick count and SPRITE_ANIM_DONE. */
void select_sprite_entry_and_clear_flags(SpriteFrameState *sprite, s16 entry_index) {
    LauncherAnimationSlot *slot;
    AnimEntry *entries;

    sprite->frame_index = entry_index;
    sprite->frame_ticks = 0;
    slot = sprite->source;
    entries = slot->entries;
    sprite->flags &= ~SPRITE_ANIM_DONE;
    sprite->frame_entry = &entries[entry_index];
}

/* Points to the current 22-byte entry, steps its index, and clamps the new index while recording
   whether it hit a limit. */
void step_and_clamp_entry_index(SpriteFrameState *sprite, s16 *index_step, s32 min_index, s32 max_index) {
    s16 step;
    s8 index;
    s32 initial_index = sprite->frame_index;
    LauncherAnimationSlot *slot = sprite->source;

    sprite->frame_entry = &slot->entries[initial_index];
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

/* Points the sprite's frame entry at the given entry of its own animation table. */
void set_animation_entry_address(SpriteFrameState *sprite, s16 entry_index) {
    LauncherAnimationSlot *slot = sprite->source;
    sprite->frame_entry = &slot->entries[entry_index];
}

/* Lets an area effect strike every actor except the player again. */
void clear_nonplayer_actor_node_flag(PlayerRecord *unused_actor) {
    ActorRecord *actor;
    ObjectNodeHeader *node;

    actor = primary_actor_record;
    for (actor = NODE_BODY(actor->creature.next_actor_header); actor != primary_actor_record;
         actor = NODE_BODY(actor->creature.next_actor_header)) {
        node = NODE_HEADER(actor);
        node->flags &= ~NODE_EFFECT_STRUCK;
    }
}

/* Returns the first actor that passes the player's target checks and is not yet struck, in the source sprite's room
 * or, if it is in none, within three tiles; else 0. */
ActorRecord *find_eligible_nearby_entity(SpriteFrameState *source_sprite) {
    ActorRecord *node;
    s16 distance_limit;
    s32 initial_limit;
    ObjectNodeHeader *next_link;
    s8 source_room;
    SpriteFrameState *candidate_sprite;

    node = primary_actor_record;
    initial_limit = 0x100;
    if (source_sprite->room_index < 0) {
        initial_limit = 4;
    }
    next_link = node->creature.next_actor_header;
    node = NODE_BODY(next_link);
    if (node != primary_actor_record) {
        do {
            ObjectNodeHeader *entry_link;
            if ((check_entity_interaction_compatibility(primary_actor_record, node) != 0) &&
                (check_actor_targetable(node) != 0) &&
                !(NODE_HEADER(node)->flags & NODE_EFFECT_STRUCK)) {
                source_room = source_sprite->room_index;
                candidate_sprite = NODE_HEADER(node)->sprite;
                if (source_room >= 0) {
                    if (source_room == candidate_sprite->room_index) {
                        return node;
                    }
                } else {
                    distance_limit = initial_limit;
                    if (get_tile_chebyshev_distance(candidate_sprite, source_sprite) < distance_limit) {
                        return node;
                    }
                }
            }
            entry_link = node->creature.next_actor_header;
            node = NODE_BODY(entry_link);
        } while (node != primary_actor_record);
    }
    return NULL;
}

/* Eases the camera toward its tracked object, blends the vertical view offset, and damps horizontal
   view offsets. */
void ease_launcher_camera(ViewSlotWork *tracker) {
    s16 blend_ticks;
    ObjectPosition *target;
    GameView *view;

    blend_ticks = tracker->transition_frames_left;
    view = &g_game_work.view;
    if (blend_ticks > 0) {
        view->view_offset.parts.vz +=
            (tracker->target_view_offset_z - view->view_offset.parts.vz) / blend_ticks;
    }
    tracker->transition_frames_left--;
    if (tracker->transition_frames_left < -128) {
        tracker->transition_frames_left = -128;
    }
    if (camera_transition_timer != 0) {
        camera_transition_timer--;
    }
    tracker->target_point.x = tracker->target->x.w.i;
    target = tracker->target;
    tracker->target_point.y = target->y.w.i;
    tracker->target_point.z = target->z.w.i;
    view->camera_position.vx +=
        (tracker->target_point.x - view->camera_position.vx) >> 2;
    view->camera_position.vy +=
        (tracker->target_point.y - view->camera_position.vy) >> 2;
    if (launcher_camera_z_ease_pending_flag[0] != 0) {
        view->camera_position.vz +=
            (tracker->target_point.z - view->camera_position.vz) >> 2;
    }
    launcher_camera_z_ease_pending_flag[0] = view->camera_position.vz != tracker->target_point.z;
    view->view_offset.parts.vx >>= 2;
    view->view_offset.parts.vy >>= 2;
}

/* Sets camera tracking mode 13, its target and timing, installs the tracking callback, and returns 1 if the target
 * changed, plus 2 if the old camera mode was not 9. */
s32 set_camera_track_target(ObjectNodeHeader *unused, ObjectPosition *target_position, s32 transition_frames_left,
                            s16 view_offset_z) {
    GameView *view = &g_game_work.view;
    ViewSlotWork *tracker = &view->slot[VIEW_SLOT_POSITION].work.tracking;
    Vec3s *target_vector = &tracker->target_point;
    s16 saved_transition_frames;
    ObjectPosition *previous_target;
    s32 change_flags;

    previous_target = tracker->target;
    tracker->target = target_position;
    tracker->unk_28 = 0;
    tracker->vector = target_vector;
    saved_transition_frames = transition_frames_left;
    change_flags = previous_target != target_position;
    if (tracker->mode != VIEW_FOLLOW_TARGET) {
        change_flags |= VIEW_WAS_NOT_FOLLOW_TARGET;
    }
    tracker->mode = VIEW_FOLLOW_SNOW_SHOOT;
    tracker->phase = 0;
    tracker->target_view_offset_z = view_offset_z;
    view->slot[VIEW_SLOT_POSITION].callback = ease_launcher_camera;
    if (change_flags & VIEW_TARGET_CHANGED) {
        camera_transition_timer = saved_transition_frames;
    }
    tracker->transition_frames_left = transition_frames_left;
    return change_flags;
}
