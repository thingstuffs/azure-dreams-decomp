#include "shared/object_node_flags.h"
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
#include "dungeon/level.h"
#include "engine/graphics.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "engine/node.h"

typedef struct ParticleEffect {
    TimedSpellBody *owner;
    u8 pad_04[0x44];
    s16 delay;
    s16 fade_step;
    s16 state;
    s16 lifetime;
} ParticleEffect;


void decrement_flagged_item_parameters(TimedSpellBody *owner, ObjectPosition *motion, SpriteFrameState *sprite);
void (*const dungeon_1870800_entry)(TimedSpellBody *, ObjectPosition *, SpriteFrameState *) = decrement_flagged_item_parameters;

/* Emits a ground-following particle trail and target burst, applies the attack, and waits for effect
   cleanup. */
void decrement_flagged_item_parameters(TimedSpellBody *owner, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 step_x;
    s32 step_y;
    s32 state;
    s32 mode;
    void (*update_particle)(void *, void *, void *);
    s32 tiles_ahead;
    s32 off_x;
    s32 off_y;
    s32 facing_shift;
    s32 dx;
    u32 magnitude;
    s32 tile_x;
    s32 tile_y;
    s32 color;
    s32 caster_tile_x;
    s32 coordinate;
    void *commands;
    s32 spawn_color;
    u32 tile_step_x;
    s32 tile_step_y;
    s32 pixel_step_x;
    u16 timer;
    u16 flags;
    u32 base_y;
    s16 ground_height;
    ActorRecord *caster_data;
    SpriteFrameState *caster_sprite;
    ObjectNodeHeader *caster_node;
    /* The caster header supplies the ground query. Each spawn then supplies its sprite. */
    void *node_or_sprite;
    ObjectNodeHeader *obj;
    ActorRecord *target;
    ParticleEffect *effect_data;
    /* Shared by the target sprite lookup and the two position copies. */
    void *binding;
    SpriteFrameState *target_sprite;
    ObjectNodeHeader *spawn_cb;
    SpriteSourceEntry *particle_anim;
    u8 *step_y_table;
    s32 pix_x;
    s32 origin_y;
    u8 origin_x;
    s32 pix_y;
    caster_data = owner->effect.caster;
    magnitude = (u16)caster_data->facing;
    facing_shift = magnitude >> 8;
    caster_sprite = NODE_HEADER(caster_data)->sprite;
    base_y = facing_shift & 0xE;
    /* The facing mask gives a byte offset into the two halfword tables. */
    step_x = dir_step_x[base_y >> 1];
    step_y_table = (u8 *)dir_step_y;
    base_y = (s32)step_y_table + base_y;
    timer = owner->ticks_left - 1;
    base_y = *(s16 *)base_y;
    step_y = base_y;
    node_or_sprite = NODE_HEADER(caster_data);
    caster_node = node_or_sprite;
    mode = (s16)owner->effect.phase;
    owner->ticks_left = timer;

    switch (mode) {
    case 0:
        if ((owner->effect.context[0] & 0x80) == 0) {
            return;
        }
        target = caster_data->target;
        tiles_ahead = 0;
        if (target == 0) {
            s32 min_height;
            s32 probe_x;
            s32 probe_y;

            off_y = 0;
            off_x = 0;
            do {
                min_height = -0x400;
                dx = ((caster_sprite->tile_x + off_x) << 6) + 0x20;
                facing_shift = ((caster_sprite->tile_y + off_y) << 6) + 0x20;
                probe_x = (u16)dx;
                probe_y = (u16)facing_shift;
                ground_height = sample_terrain_surface_height(probe_x, probe_y, min_height);
                if ((s16)check_enabled_neighbor_height(probe_x, probe_y, ground_height, caster_data->facing,
                                       caster_data->target) != 0) {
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
            binding = NODE_HEADER(target)->sprite;
            target_sprite = binding;
            caster_tile_x = caster_sprite->tile_x;
            base_y = target_sprite->tile_x;
            facing_shift = target_sprite->tile_y;
            dx = base_y - caster_tile_x;
            base_y = caster_sprite->tile_y;
            facing_shift -= base_y;
            if (((u16)target_sprite->flags & 0x8000) &&
                (sprite->flags & 0x8000)) {
                owner->effect.phase = 2;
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
            if (caster_data->target != 0) {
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
        pix_x = (origin_x + tile_step_x) << 6;
        tile_step_x = step_y * state;
        state = pixel_step_x + 0x20;
        pix_x += state;
        motion->x.w.i = pix_x;
        origin_y = caster_sprite->tile_y;
        motion->velocity_x.w.i = step_x << 4;
        motion->velocity_y.w.i = step_y << 4;
        pix_y = (origin_y + tile_step_y) << 6;
        state = tile_step_x + 0x20;
        pix_y += state;
        motion->y.w.i = pix_y;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        owner->effect.phase++;
        return;

    case 1:
        ground_height = sample_terrain_surface_height((u16)motion->x.w.i,
                            (u16)motion->y.w.i,
                            caster_node->position->z.w.i - 0x30);
        motion->z.w.i = ground_height;
        if (ground_height >= 0x200) {
            motion->z.w.i = caster_node->position->z.w.i;
        }
        spawn_cb = &scene_object_list_anchor;
        obj = allocate_list_node(0x112, spawn_cb);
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
            spawn_color = 0xC00000;
            spawn_position->z.v = coordinate;
            work->scale_y = 0x1000;
            work->scale_x = 0x1000;
            work->tpage_abr = 0x60;
            work->flags |= 0xC;
            work->frame_entry = countdown_sprite_entries;
            commands = ((SpriteSourceEntry *)countdown_sprite_entries)->source;
            spawn_color |= 0x8080;
            work->frame_index = 0;
            work->frame_ticks = 0;
            work->color.word = spawn_color;
            work->source = commands;
            effect_data->owner = owner;
            effect_data->delay = rand() & 3;
            effect_data->lifetime = (rand() & 3) + 8;
            effect_data->fade_step = (rand() & 7) + 0xC;
            effect_data->state = 0;
        }
        if ((s16)owner->ticks_left <= 0) {
            if (caster_data->target != 0) {
                owner->ticks_left = 4;
                owner->effect.phase++;
                tile_x = caster_data->target_tile_x;
                motion->x.w.i = (tile_x << 6) + 0x20;
                tile_y = caster_data->target_tile_y;
                motion->velocity_y.v = 0;
                motion->velocity_x.v = 0;
                motion->y.w.i = (tile_y << 6) + 0x20;
                obj = allocate_list_node(0x112, spawn_cb);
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
                    spawn_color = 0x600000;
                    spawn_position->z.v = coordinate;
                    work->scale_x = 0x2000;
                    work->scale_y = 0x2800;
                    work->tpage_abr = 0x20;
                    work->flags |= 0xC;
                    work->frame_entry = countdown_sprite_entries;
                    commands = ((SpriteSourceEntry *)countdown_sprite_entries)->source;
                    spawn_color |= 0x6060;
                    work->frame_index = 0;
                    work->frame_ticks = 0;
                    work->color.word = spawn_color;
                    work->source = commands;
                    effect_data->owner = owner;
                    timer = owner->ticks_left;
                    effect_data->lifetime = 8;
                    effect_data->fade_step = 8;
                    effect_data->state = 0;
                    effect_data->delay = timer;
                }
                dx = 0x3C;
                update_particle = delay_and_fade_particle;
                particle_anim = (SpriteSourceEntry *)directional_effect_entries;
                do {
                    obj = allocate_list_node(0x312, &scene_object_list_anchor.next);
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
                        work->scale_y = 0x800;
                        work->scale_x = 0x800;
                        work->tpage_abr = 0x60;
                        work->frame_entry = particle_anim;
                        work->flags |= 0xC;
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
                            0xFFF7FFFF - rand();
                        effect_data->owner = owner;
                        effect_data->delay = 2;
                        effect_data->lifetime = (rand() & 7) + 8;
                        effect_data->fade_step = 0x10;
                        effect_data->state = 0;
                    }
                    dx--;
                } while (dx >= 0);
            } else {
                owner->ticks_left = 4;
                owner->effect.phase = 3;
            }
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        return;

    case 2:
        if ((s16)timer > 0) {
            return;
        }
        if (caster_data->target != 0) {
            apply_attack_power_and_element_effects(caster_data->target, 0x13,
                          owner->effect.variant, 2,
                          caster_data->facing, caster_data, mode);
        }
        owner->ticks_left = 0x10;
        owner->effect.phase++;
        return;

    case 3:
        flags = owner->particle_flags;
        if ((s16)owner->particle_flags & 0x8000) {
            owner->particle_flags = flags & 0x7FFF;
            return;
        }
        if ((s16)timer > 0) {
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_HEADER(owner)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    default:
        return;
    }
}

struct SpriteFrameState;

/* Delay a spawned particle, then integrate its motion and fade until deletion.
 * Retail: [file 0x1870FDC,0x1871178), [RAM 0x800247DC,0x80024978).
 */
void delay_and_fade_particle(void *effect, void *position, void *primitive)
{
    ParticleEffect *p = effect;
    ObjectPosition *motion = position;
    SpriteFrameState *sprite = primitive;

    p->owner->particle_flags |= 0x8000;
    switch (p->state) {
    case 0:
        if (--p->delay <= 0) {
            register_node(NODE_HEADER(p), project_sprite_chain);
            p->state++;
        }
        break;
    case 1:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & 0x6000) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (motion->velocity_z.v != 0) {
            motion->z.v += motion->velocity_z.v;
            motion->velocity_z.v += 0x8000 + (rand() & 0xFFF);
        }
        if (--p->lifetime <= 0) {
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
