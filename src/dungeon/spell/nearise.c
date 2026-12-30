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

void (*const nearise_entry)(TimedSpellBody *, ObjectPosition *, SpriteFrameState *) = update_nearise_spell;

/* SpellEffectHeader.phase of update_nearise_spell. */
enum TrailStrikePhase {
    TRAIL_STRIKE_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim */
    TRAIL_STRIKE_ADVANCE = 1, /* a sprite on the ground every tick; at the target a large one and the sparks; without a target go to WAIT_PARTS */
    TRAIL_STRIKE_HIT = 2, /* hit the target after four ticks, or at once if it and the spell were off screen */
    TRAIL_STRIKE_WAIT_PARTS = 3, /* wait until the count has run out and no part reports, then remove */
};

/* Values of ParticleEffect.state. */
enum NeariseParticleState {
    NEARISE_WAIT_TO_DRAW = 0, /* Count down the initial delay, then register the sprite for drawing */
    NEARISE_MOVE_AND_FADE = 1, /* Move and fade, and start the animation again at each end */
};

/* Emits a ground-following particle trail and target burst, applies the attack, and waits for effect
   cleanup. */
void update_nearise_spell(TimedSpellBody *owner, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 step_x;
    s32 step_y;
    s32 distance_y;
    s32 launch_advance;
    s32 start_ticks;
    s32 tile_offset;
    s32 mode;
    s32 tiles_ahead;
    s32 off_x;
    s32 off_y;
    s32 facing_offset_y_or_count;
    s32 offset_x_or_count;
    u32 travel_ticks;
    s32 tile_x;
    s32 tile_y;
    void *commands;
    u32 launch_offset;
    s32 tile_step_y;
    s32 launch_offset_x;
    s16 timer;
    s16 ground_height;
    ActorRecord *caster_data;
    SpriteFrameState *caster_sprite;
    ObjectNodeHeader *caster_node;
    /* The caster header supplies the ground query. Each spawn then supplies its sprite. */
    SpriteFrameState *particle_sprite;
    ObjectNodeHeader *obj;
    ActorRecord *target;
    ParticleEffect *effect_data;
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *list_anchor;
    s32 world_x;
    s32 origin_y;
    u8 origin_x;
    s32 world_y;
    caster_data = owner->effect.caster;
    facing_offset_y_or_count = FACING_DIRECTION(caster_data->creature.facing);
    caster_sprite = NODE_HEADER(caster_data)->sprite;
    step_x = dir_step_x[facing_offset_y_or_count];
    step_y = dir_step_y[facing_offset_y_or_count];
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
        if (target == NULL) {
            s32 probe_x;
            s32 probe_y;

            off_y = 0;
            off_x = 0;
            do {
                offset_x_or_count = tile_center(caster_sprite->tile_x + off_x);
                facing_offset_y_or_count = tile_center(caster_sprite->tile_y + off_y);
                probe_x = (u16)offset_x_or_count;
                probe_y = (u16)facing_offset_y_or_count;
                ground_height = sample_terrain_surface_height(probe_x, probe_y, TERRAIN_FROM_TOP);
                if (check_enabled_neighbor_height(probe_x, probe_y, ground_height, caster_data->creature.facing,
                                                  caster_data->creature.target) != 0) {
                    break;
                }
                tiles_ahead++;
                off_y += step_y;
                off_x += step_x;
            } while (tiles_ahead < 2);
            offset_x_or_count = step_x * tiles_ahead;
            facing_offset_y_or_count = step_y * tiles_ahead;
        } else {
            target_sprite = NODE_HEADER(target)->sprite;
            offset_x_or_count = target_sprite->tile_x - caster_sprite->tile_x;
            facing_offset_y_or_count = target_sprite->tile_y - caster_sprite->tile_y;
            if ((target_sprite->flags & SPRITE_OFFSCREEN) &&
                (sprite->flags & SPRITE_OFFSCREEN)) {
                owner->effect.phase = TRAIL_STRIKE_HIT;
                owner->ticks_left = 0;
                return;
            }
        }
        tiles_ahead = abs(offset_x_or_count);
        distance_y = abs(facing_offset_y_or_count);
        if (tiles_ahead < distance_y) {
            tiles_ahead = distance_y;
        }
        travel_ticks = tiles_ahead * 4;
        owner->ticks_left = travel_ticks;
        switch (tiles_ahead) {
        case 0:
            offset_x_or_count = 0;
            facing_offset_y_or_count = 2;
            owner->ticks_left = 0;
            break;
        case 1:
            offset_x_or_count = 0;
            facing_offset_y_or_count = 3;
            start_ticks = facing_offset_y_or_count;
            if (caster_data->creature.target != NULL) {
                start_ticks = 1;
            }
            owner->ticks_left = start_ticks;
            break;
        default:
            offset_x_or_count = 1;
            facing_offset_y_or_count = 0;
            owner->ticks_left -= 2;
            break;
        }
        launch_offset = step_x * offset_x_or_count;
        launch_advance = facing_offset_y_or_count << 4;
        launch_offset_x = step_x * launch_advance;
        tile_step_y = step_y * offset_x_or_count;
        origin_x = caster_sprite->tile_x;
        world_x = (origin_x + launch_offset) << TILE_SHIFT;
        launch_offset = step_y * launch_advance;
        tile_offset = launch_offset_x + TILE_SIZE / 2;
        world_x += tile_offset;
        position->x.w.i = world_x;
        origin_y = caster_sprite->tile_y;
        position->velocity_x.w.i = step_x << 4;
        position->velocity_y.w.i = step_y << 4;
        world_y = (origin_y + tile_step_y) << TILE_SHIFT;
        tile_offset = launch_offset + TILE_SIZE / 2;
        world_y += tile_offset;
        position->y.w.i = world_y;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        owner->effect.phase++;
        return;

    case TRAIL_STRIKE_ADVANCE:
        ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      caster_node->position->z.w.i - 48);
        position->z.w.i = ground_height;
        if (ground_height >= TERRAIN_NO_FLOOR) {
            position->z.w.i = caster_node->position->z.w.i;
        }
        list_anchor = &scene_object_list_anchor;
        obj = alloc_list_node(NODE_WITH_ANIMATION, &list_anchor->next);
        if (obj != NULL) {
            obj->update_callback = delay_and_fade_particle;
            particle_sprite = obj->sprite;
            obj->position->x.v = position->x.v;
            obj->position->y.v = position->y.v;
            effect_data = NODE_BODY(obj);
            obj->position->z.v = position->z.v;
            particle_sprite->scale_x = particle_sprite->scale_y = ONE;
            particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
            particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            particle_sprite->frame_entry = countdown_sprite_entries;
            commands = countdown_sprite_entries->source;
            particle_sprite->frame_index = 0;
            particle_sprite->frame_ticks = 0;
            particle_sprite->color.word = 0x00C08080;
            particle_sprite->source = commands;
            effect_data->owner = owner;
            effect_data->delay = rand() & 3;
            effect_data->ticks_until_fade = (rand() & 3) + 8;
            effect_data->fade_step = (rand() & 7) + 0xC;
            effect_data->state = NEARISE_WAIT_TO_DRAW;
        }
        if (owner->ticks_left <= 0) {
            if (caster_data->creature.target != NULL) {
                owner->ticks_left = 4;
                owner->effect.phase++;
                tile_x = caster_data->creature.target_tile_x;
                position->x.w.i = tile_center(tile_x);
                tile_y = caster_data->creature.target_tile_y;
                position->velocity_x.v = position->velocity_y.v = 0;
                position->y.w.i = tile_center(tile_y);
                obj = alloc_list_node(NODE_WITH_ANIMATION, &list_anchor->next);
                if (obj != NULL) {
                    obj->update_callback = delay_and_fade_particle;
                    particle_sprite = obj->sprite;
                    obj->position->x.v = position->x.v;
                    obj->position->y.v = position->y.v;
                    effect_data = NODE_BODY(obj);
                    obj->position->z.v = position->z.v;
                    particle_sprite->scale_x = ONE * 2;
                    particle_sprite->scale_y = ONE * 5 / 2;
                    particle_sprite->tpage_abr = BLEND_ADD;
                    particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle_sprite->frame_entry = countdown_sprite_entries;
                    commands = countdown_sprite_entries->source;
                    particle_sprite->frame_index = 0;
                    particle_sprite->frame_ticks = 0;
                    particle_sprite->color.word = 0x00606060;
                    particle_sprite->source = commands;
                    effect_data->owner = owner;
                    timer = owner->ticks_left;
                    effect_data->ticks_until_fade = 8;
                    effect_data->fade_step = 8;
                    effect_data->state = NEARISE_WAIT_TO_DRAW;
                    effect_data->delay = timer;
                }
                offset_x_or_count = 0x3C;
                while (offset_x_or_count >= 0) {
                    obj = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                    if (obj != NULL) {
                        particle_sprite = obj->sprite;
                        obj->update_callback = delay_and_fade_particle;
                        obj->position->x.w.i =
                            position->x.w.i + (rand() & 0x3F) - 0x20;
                        obj->position->y.w.i =
                            position->y.w.i + (rand() & 0x3F) - 0x20;
                        obj->position->z.w.i =
                            position->z.w.i - (rand() & 0x1F);
                        particle_sprite->scale_x = particle_sprite->scale_y = ONE / 2;
                        particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
                        particle_sprite->frame_entry = directional_effect_entries;
                        particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        commands = directional_effect_entries->source;
                        particle_sprite->frame_index = 0;
                        particle_sprite->frame_ticks = 0;
                        particle_sprite->color.word = COLOR_NEUTRAL;
                        particle_sprite->source = commands;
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
                        effect_data->state = NEARISE_WAIT_TO_DRAW;
                    }
                    offset_x_or_count--;
                }
            } else {
                owner->ticks_left = 4;
                owner->effect.phase = TRAIL_STRIKE_WAIT_PARTS;
            }
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        return;

    case TRAIL_STRIKE_HIT:
        if (timer > 0) {
            return;
        }
        if (caster_data->creature.target != NULL) {
            apply_attack_power_and_element_effects(caster_data->creature.target, 0x13,
                                                   owner->effect.variant, ACTOR_ELEMENT_WATER,
                                                   caster_data->creature.facing, caster_data, mode);
        }
        owner->ticks_left = 16;
        owner->effect.phase++;
        return;

    case TRAIL_STRIKE_WAIT_PARTS:
        if (owner->particle_flags & SPELL_PART_ALIVE) {
            owner->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        if (timer > 0) {
            return;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(owner);
    /* fallthrough */
    default:
        return;
    }
}

struct SpriteFrameState;

/* Shows a spell particle after a delay, moves it with a random pull downward if it has vertical speed, and after its
 * lifetime darkens it until it is removed. */
void delay_and_fade_particle(ParticleEffect *particle, ObjectPosition *position, SpriteFrameState *sprite) {

    particle->owner->particle_flags |= SPELL_PART_ALIVE;
    switch (particle->state) {
    case NEARISE_WAIT_TO_DRAW:
        if (--particle->delay <= 0) {
            register_node(NODE_HEADER(particle), project_sprite_chain);
            particle->state++;
        }
        break;
    case NEARISE_MOVE_AND_FADE:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        if (position->velocity_z.v != 0) {
            position->z.v += position->velocity_z.v;
            position->velocity_z.v += 0x8000 + (rand() & 0xFFF);
        }
        if (--particle->ticks_until_fade <= 0) {
            if (sprite->color.c.r >= particle->fade_step) {
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b -= particle->fade_step;
            } else {
                NODE_HEADER(particle)->flags |= NODE_REMOVE; /* header precedes the record */
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
        break;
    }
}
