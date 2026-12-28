#include "shared/object_node_flags.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"
#include "slus/imports.h"
#include "shared/audio_commands.h"
/* Ground-following attack particles, delayed fades, and target impact bursts. */
#include "modules/dungeon_ovl_1870800.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "dungeon/actor.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "engine/node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/level/terrain_surface_height_api.h"

void (*const dungeon_1870800_entry)(TimedSpellBody *, ObjectPosition *, SpriteFrameState *) = update_nearise_spell;

/* SpellEffectHeader.phase of update_ground_trail_strike_spell. */
enum TrailStrikePhase {
    TRAIL_STRIKE_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim */
    TRAIL_STRIKE_ADVANCE = 1, /* a sprite on the ground every tick; at the target a large one and the sparks; without a target go to WAIT_PARTS */
    TRAIL_STRIKE_HIT = 2, /* hit the target after four ticks */
    TRAIL_STRIKE_WAIT_PARTS = 3, /* wait until no part is left, then remove */
};

/* Emits a ground-following particle trail and target burst, applies the attack, and waits for effect
   cleanup. */
void update_nearise_spell(TimedSpellBody *owner, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 step_x;
    s32 step_y;
    s32 state;
    s32 mode;
    void (*update_particle)(ParticleEffect *, ObjectPosition *, SpriteFrameState *);
    s32 tiles_ahead;
    s32 off_x;
    s32 off_y;
    s32 facing_shift;
    s32 dx;
    u32 magnitude;
    s32 tile_x;
    s32 tile_y;
    s32 color;
    s32 coordinate;
    void *commands;
    u32 tile_step_x;
    s32 tile_step_y;
    s32 pixel_step_x;
    s16 timer;
    u16 flags;
    s16 ground_height;
    ActorRecord *caster_data;
    SpriteFrameState *caster_sprite;
    ObjectNodeHeader *caster_node;
    /* The caster header supplies the ground query. Each spawn then supplies its sprite. */
    void *node_or_sprite;
    ObjectNodeHeader *obj;
    ActorRecord *target;
    ParticleEffect *effect_data;
    /* The position of each new trail sprite. */
    void *binding;
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *spawn_cb;
    SpriteSourceEntry *particle_anim;
    s32 pix_x;
    s32 origin_y;
    u8 origin_x;
    s32 pix_y;
    caster_data = owner->effect.caster;
    facing_shift = FACING_DIRECTION(caster_data->creature.facing);
    caster_sprite = NODE_HEADER(caster_data)->sprite;
    step_x = dir_step_x[facing_shift];
    step_y = dir_step_y[facing_shift];
    timer = owner->ticks_left - 1;
    caster_node = NODE_HEADER(caster_data);
    mode = owner->effect.phase;
    owner->ticks_left = timer;

    switch (mode) {
    case TRAIL_STRIKE_WAIT_RELEASE:
        if ((owner->effect.context[0] & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        target = caster_data->creature.target;
        tiles_ahead = 0;
        if (target == 0) {
            s32 probe_x;
            s32 probe_y;

            off_y = 0;
            off_x = 0;
            do {
                dx = tile_center(caster_sprite->tile_x + off_x);
                facing_shift = tile_center(caster_sprite->tile_y + off_y);
                probe_x = (u16)dx;
                probe_y = (u16)facing_shift;
                ground_height = sample_terrain_surface_height(probe_x, probe_y, TERRAIN_FROM_TOP);
                if (check_enabled_neighbor_height(probe_x, probe_y, ground_height, caster_data->creature.facing,
                                       caster_data->creature.target) != 0) {
                    break;
                }
                tiles_ahead++;
                off_y += step_y;
                off_x += step_x;
                if (tiles_ahead >= 2) {
                    break;
                }
            } while (1);
            dx = step_x * tiles_ahead;
            facing_shift = step_y * tiles_ahead;
        } else {
            target_sprite = NODE_HEADER(target)->sprite;
            dx = target_sprite->tile_x - caster_sprite->tile_x;
            facing_shift = target_sprite->tile_y - caster_sprite->tile_y;
            if ((target_sprite->flags & SPRITE_OFFSCREEN) &&
                (sprite->flags & SPRITE_OFFSCREEN)) {
                owner->effect.phase = TRAIL_STRIKE_HIT;
                owner->ticks_left = 0;
                return;
            }
        }
        tiles_ahead = abs(dx);
        state = abs(facing_shift);
        if (tiles_ahead < state) {
            tiles_ahead = state;
        }
        magnitude = tiles_ahead * 4;
        owner->ticks_left = magnitude;
        switch (tiles_ahead) {
        case 0:
            dx = 0;
            facing_shift = 2;
            owner->ticks_left = 0;
            break;
        case 1:
            dx = 0;
            facing_shift = 3;
            state = facing_shift;
            if (caster_data->creature.target != 0) {
                state = 1;
            }
            owner->ticks_left = state;
            break;
        default:
            dx = 1;
            facing_shift = 0;
            owner->ticks_left -= 2;
            break;
        }
        tile_step_x = step_x * dx;
        state = facing_shift << 4;
        pixel_step_x = step_x * state;
        tile_step_y = step_y * dx;
        origin_x = caster_sprite->tile_x;
        pix_x = (origin_x + tile_step_x) << TILE_SHIFT;
        tile_step_x = step_y * state;
        state = pixel_step_x + TILE_SIZE / 2;
        pix_x += state;
        motion->x.w.i = pix_x;
        origin_y = caster_sprite->tile_y;
        motion->velocity_x.w.i = step_x << 4;
        motion->velocity_y.w.i = step_y << 4;
        pix_y = (origin_y + tile_step_y) << TILE_SHIFT;
        state = tile_step_x + TILE_SIZE / 2;
        pix_y += state;
        motion->y.w.i = pix_y;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        owner->effect.phase++;
        return;

    case TRAIL_STRIKE_ADVANCE:
        ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                            caster_node->position->z.w.i - 0x30);
        motion->z.w.i = ground_height;
        if (ground_height >= TERRAIN_NO_FLOOR) {
            motion->z.w.i = caster_node->position->z.w.i;
        }
        spawn_cb = &scene_object_list_anchor;
        obj = allocate_list_node(NODE_WITH_ANIMATION, &spawn_cb->next);
        if (obj != 0) {
            ObjectPosition *spawn_position;
            SpriteFrameState *work;

            obj->update_callback = delay_and_fade_particle;
            binding = obj->position;
            spawn_position = binding;
            node_or_sprite = obj->sprite;
            work = node_or_sprite;
            coordinate = motion->x.v;
            spawn_position->x.v = coordinate;
            binding = obj->position;
            spawn_position = binding;
            coordinate = motion->y.v;
            effect_data = NODE_BODY(obj);
            spawn_position->y.v = coordinate;
            binding = obj->position;
            spawn_position = binding;
            coordinate = motion->z.v;
            spawn_position->z.v = coordinate;
            work->scale_x = work->scale_y = ONE;
            work->tpage_abr = BLEND_ADD_QUARTER;
            work->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            work->frame_entry = countdown_sprite_entries;
            commands = countdown_sprite_entries->source;
            work->frame_index = 0;
            work->frame_ticks = 0;
            work->color.word = 0x00C08080;
            work->source = commands;
            effect_data->owner = owner;
            effect_data->delay = rand() & 3;
            effect_data->ticks_until_fade = (rand() & 3) + 8;
            effect_data->fade_step = (rand() & 7) + 0xC;
            effect_data->state = 0;
        }
        if (owner->ticks_left <= 0) {
            if (caster_data->creature.target != 0) {
                owner->ticks_left = 4;
                owner->effect.phase++;
                tile_x = caster_data->creature.target_tile_x;
                motion->x.w.i = tile_center(tile_x);
                tile_y = caster_data->creature.target_tile_y;
                motion->velocity_x.v = motion->velocity_y.v = 0;
                motion->y.w.i = tile_center(tile_y);
                obj = allocate_list_node(NODE_WITH_ANIMATION, &spawn_cb->next);
                if (obj != 0) {
                    ObjectPosition *spawn_position;
                    SpriteFrameState *work;

                    obj->update_callback = delay_and_fade_particle;
                    binding = obj->position;
                    spawn_position = binding;
                    node_or_sprite = obj->sprite;
                    work = node_or_sprite;
                    coordinate = motion->x.v;
                    spawn_position->x.v = coordinate;
                    binding = obj->position;
                    spawn_position = binding;
                    coordinate = motion->y.v;
                    effect_data = NODE_BODY(obj);
                    spawn_position->y.v = coordinate;
                    binding = obj->position;
                    spawn_position = binding;
                    coordinate = motion->z.v;
                    spawn_position->z.v = coordinate;
                    work->scale_x = ONE * 2;
                    work->scale_y = ONE * 5 / 2;
                    work->tpage_abr = BLEND_ADD;
                    work->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    work->frame_entry = countdown_sprite_entries;
                    commands = countdown_sprite_entries->source;
                    work->frame_index = 0;
                    work->frame_ticks = 0;
                    work->color.word = 0x00606060;
                    work->source = commands;
                    effect_data->owner = owner;
                    timer = owner->ticks_left;
                    effect_data->ticks_until_fade = 8;
                    effect_data->fade_step = 8;
                    effect_data->state = 0;
                    effect_data->delay = timer;
                }
                dx = 0x3C;
                update_particle = delay_and_fade_particle;
                particle_anim = directional_effect_entries;
                while (dx >= 0) {
                    obj = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                    if (obj != 0) {
                        SpriteFrameState *work;
                        node_or_sprite = obj->sprite;
                        work = node_or_sprite;
                        obj->update_callback = update_particle;
                        obj->position->x.w.i =
                            motion->x.w.i + (rand() & 0x3F) - 0x20;
                        obj->position->y.w.i =
                            motion->y.w.i + (rand() & 0x3F) - 0x20;
                        obj->position->z.w.i =
                            motion->z.w.i - (rand() & 0x1F);
                        color = 0x800000;
                        work->scale_x = work->scale_y = ONE / 2;
                        work->tpage_abr = BLEND_ADD_QUARTER;
                        work->frame_entry = particle_anim;
                        work->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        commands = particle_anim->source;
                        color |= 0x8080;
                        work->frame_index = 0;
                        work->frame_ticks = 0;
                        work->color.word = color;
                        work->source = commands;
                        obj->position->velocity_x.v =
                            step_x * (rand() << 3);
                        effect_data = NODE_BODY(obj);
                        obj->position->velocity_y.v =
                            step_y * (rand() << 3);
                        obj->position->velocity_z.v =
                            -0x80001 - rand();
                        effect_data->owner = owner;
                        effect_data->delay = 2;
                        effect_data->ticks_until_fade = (rand() & 7) + 8;
                        effect_data->fade_step = 0x10;
                        effect_data->state = 0;
                    }
                    dx--;
                }
            } else {
                owner->ticks_left = 4;
                owner->effect.phase = TRAIL_STRIKE_WAIT_PARTS;
            }
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        return;

    case TRAIL_STRIKE_HIT:
        if (timer > 0) {
            return;
        }
        if (caster_data->creature.target != 0) {
            apply_attack_power_and_element_effects(caster_data->creature.target, 0x13,
                          owner->effect.variant, ACTOR_ELEMENT_WATER,
                          caster_data->creature.facing, caster_data, mode);
        }
        owner->ticks_left = 0x10;
        owner->effect.phase++;
        return;

    case TRAIL_STRIKE_WAIT_PARTS:
        flags = owner->particle_flags;
        if (owner->particle_flags & SPELL_PART_ALIVE) {
            owner->particle_flags = flags & ~SPELL_PART_ALIVE;
            return;
        }
        if (timer > 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(owner);
    /* fallthrough */
    default:
        return;
    }
}

struct SpriteFrameState;

/* Shows a spell particle after a delay, moves it with a random pull downward if it has vertical speed, and after its
 * lifetime darkens it until it is removed. */
void delay_and_fade_particle(ParticleEffect *p, ObjectPosition *motion, SpriteFrameState *sprite)
{

    p->owner->particle_flags |= SPELL_PART_ALIVE;
    switch (p->state) {
    case 0:
        if (--p->delay <= 0) {
            register_node(NODE_HEADER(p), project_sprite_chain);
            p->state++;
        }
        break;
    case 1:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (motion->velocity_z.v != 0) {
            motion->z.v += motion->velocity_z.v;
            motion->velocity_z.v += 0x8000 + (rand() & 0xFFF);
        }
        if (--p->ticks_until_fade <= 0) {
            if (sprite->color.c.r >= p->fade_step) {
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b -= p->fade_step;
            } else {
                NODE_HEADER(p)->flags |= NODE_REMOVE; /* header precedes the record */
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
        break;
    }
}
