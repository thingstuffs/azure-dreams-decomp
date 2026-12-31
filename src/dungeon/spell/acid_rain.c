#include "common.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "dungeon/actor.h"
#include "dungeon/actor/object.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/item/category.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/spell/acid_rain.h"
#include "dungeon/system.h"
#include "slus/imports.h"
#include "town/line_packets.h"

/* The spell Acid Rain: drops fall around the point that the view looks at and splash on the ground. After half the
 * time the enemies near the player are attacked with water, and the metal weapons and shields of everyone there can
 * rust. The other routines are the drops, the lines that they draw and their impacts. */

/* FallingParticleEffectBody.phase */
enum FallingParticlePhase {
    FALLING_PARTICLE_BEGIN = 0,
    FALLING_PARTICLE_GROW = 1, /* the head falls, the tail stays */
    FALLING_PARTICLE_FALL = 2,
    FALLING_PARTICLE_LAND = 3, /* the tail follows to the ground */
    FALLING_PARTICLE_END = 0xFF, /* also when there is no floor below */
};

typedef struct FallingParticleEffectBody {
    FallingParticleFieldSpellBody *owner;
    u8 pad_04[0x8];
    SVECTOR tail; /* far end of the streak draw_gradient_line_chain projects */
    u8 pad_14[0x8];
    Fixed1616 pos_x;
    Fixed1616 pos_y;
    Fixed1616 pos_z;
    Fixed1616 velocity_x;
    u8 pad_2C[0x4];
    Fixed1616 velocity_z;
    u8 pad_34[0x14];
    s16 ticks_left;
    u8 pad_4A[0x2];
    s16 phase;
} FallingParticleEffectBody;

/* particle node body passed to drop_particle_to_terrain_and_spawn_impact */

/* Body of the impact node a falling particle leaves on the ground: the owner whose flags the node's update callback sets. */
typedef struct FallingParticleImpactBody {
    void *owner;
} FallingParticleImpactBody;

/* spell.phase of the spell with the field of particles. */
enum ParticleFieldSpellPhase {
    PARTICLE_FIELD_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then play the CD cue */
    PARTICLE_FIELD_RUN = 1, /* create particles; with 30 ticks left do the damage to the actors around that are not on the player's side */
    PARTICLE_FIELD_FINISH = 0xFF, /* wait until no part was updated, then remove */
};

/* The module entry: a pointer to the Acid Rain spell update. */
void (*const acid_rain_entry)(FallingParticleFieldSpellBody *, ObjectPosition *) = update_acid_rain_spell;

static void drop_particle_to_terrain_and_spawn_impact(FallingParticleEffectBody *effect);

static s32 draw_gradient_line_chain(FallingParticleEffectBody *body, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite);

static void animate_random_color_impact(struct FallingParticleImpactBody *action, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite);

/* Lowers by one the amount of the actor's metal weapon and metal shield, down to -99, unless the equipment is
 * rustproof; returns how many changed. */
static s32 rust_metal_weapon_and_shield(ActorRecord *actor) {
    s32 changed_count;
    DungeonItemEntry *entry;

    changed_count = 0;
    if (is_actor_equipment_rustproof(actor) != 0) {
        return changed_count;
    }
    entry = actor->creature.weapon;
    if (entry != NULL) {
        u8 category = entry->kind;
        u8 column = entry->subtype;
        ItemRecord *records = item_category_groups[category].records.full;
        if (((s16)records[column].flags & ITEM_METAL) != 0 &&
            entry->amount >= -0x62) {
            entry->amount--;
            changed_count = 1;
        }
    }
    entry = actor->creature.shield;
    if (entry != NULL) {
        u8 category = entry->kind;
        u8 column = entry->subtype;
        ItemRecord *records = item_category_groups[category].records.full;
        if (((s16)records[column].flags & ITEM_METAL) != 0) {
            if (entry->amount >= -0x62) {
                entry->amount--;
                changed_count += 1;
            }
        }
    }
    return changed_count;
}

/* Drops a field of particles, then attacks enemies in the player's room or beside the player with water; tries to
 * rust metal weapons and shields there, allies' too. */
void update_acid_rain_spell(FallingParticleFieldSpellBody *self, ObjectPosition *position) {
    ActorRecord *caster;
    ObjectPosition *field_position;
    FallingParticleEffectBody *particle_body;
    ActorRecord *target;
    ObjectNodeHeader *particle;
    s32 spawn_roll;
    s16 state;
    s32 spawn_index;
    s32 origin_component;
    s32 random_value;
    s32 spawn_coord;
    s32 particle_flags;
    s32 center_z;

    state = self->spell.phase;
    caster = self->spell.caster;
    field_position = position;
    switch (state) {
    case PARTICLE_FIELD_WAIT_RELEASE:
        if ((*self->spell.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }
        *field_position = view_reference_entity;
        self->center_x = view_reference_entity.x.w.i;
        self->center_y = view_reference_entity.y.w.i;
        center_z = (u16)view_reference_entity.z.w.i;
        self->phase_ticks_left = 60;
        self->spell.phase++;
        self->center_z = center_z;
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        /* fallthrough */
    case PARTICLE_FIELD_RUN:
        spawn_index = 60 - self->phase_ticks_left;
        if (spawn_index >= 8) {
            spawn_index = 8;
        }
        if (spawn_index >= 0) {
            do {
                particle = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    particle->update_callback = drop_particle_to_terrain_and_spawn_impact;
                    register_node(particle, draw_gradient_line_chain);
                    particle_body = NODE_BODY(particle);

                    spawn_roll = rand();
                    random_value = spawn_roll;
                    origin_component = self->center_x;
                    spawn_roll = random_value / 512;
                    spawn_coord = origin_component + ((random_value % 512)) - 0x100;
                    if (spawn_coord < 0) {
                        spawn_coord = 0;
                    }
                    particle_body->tail.vx = spawn_coord;
                    particle_body->pos_x.w.i = spawn_coord;

                    spawn_roll = rand();
                    random_value = spawn_roll;
                    origin_component = self->center_y;
                    spawn_roll = random_value / 512;
                    spawn_coord = origin_component + ((random_value % 512)) - 0x100;
                    if (spawn_coord < 0) {
                        spawn_coord = 0;
                    }
                    particle_body->tail.vy = spawn_coord;
                    particle_body->pos_y.w.i = spawn_coord;

                    spawn_coord = self->center_z - 0x100;
                    particle_body->tail.vz = spawn_coord;
                    particle_body->pos_z.w.i = spawn_coord;
                    particle_body->owner = self;
                }
                spawn_index--;
            } while (spawn_index >= 0);
        }

        if (self->phase_ticks_left == 30) {
            target = primary_actor_record;
            if (target != NULL) {
                ActorRecord *lookup_origin = target;
                while ((target = find_next_actor_in_room_or_adjacent(reference_tile_object.tile_x,
                                                                     reference_tile_object.tile_y, lookup_origin,
                                                                     target)) != NULL) {
                    if ((target->creature.state_flags & ACTOR_PLAYER_SIDE) == 0) {
                        apply_attack_power_and_element_effects(target, 0x20, self->spell.variant,
                                                               ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                                               caster->creature.facing, caster, 2);
                    }
                    rust_metal_weapon_and_shield(target);
                }
            }
        }

        self->phase_ticks_left--;
        if (self->phase_ticks_left > 0) {
            return;
        }
        self->phase_ticks_left = 8;
        self->spell.phase = PARTICLE_FIELD_FINISH;
        return;

    case PARTICLE_FIELD_FINISH:
        self->phase_ticks_left--;
        if (self->phase_ticks_left > 0) {
            return;
        }
        particle_flags = (s16)self->particle_flags;
        if ((particle_flags & SPELL_PART_ALIVE) != 0) {
            self->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(self);

        return;
    default:
        return;
    }
}

/* Moves a particle toward the terrain, spawns a random impact sprite on contact, and retires it afterward. */
static void drop_particle_to_terrain_and_spawn_impact(FallingParticleEffectBody *effect) {
    s32 ticks_left;
    s32 surface_height;
    s16 tail_z;
    SpriteFrameState *impact_sprite;
    ObjectNodeHeader *impact_effect;
    FallingParticleImpactBody *impact_body;
    FallingParticleFieldSpellBody *owner;

    owner = effect->owner;
    effect->ticks_left--;
    owner->particle_flags |= SPELL_PART_ALIVE;
    switch (effect->phase) {
    case FALLING_PARTICLE_BEGIN:
        effect->ticks_left = 3;
        effect->velocity_x.w.i = -4;
        effect->velocity_z.w.i = 0x10;
        effect->phase++;

                        /* fallthrough */
    case FALLING_PARTICLE_GROW:
        effect->pos_x.v += effect->velocity_x.v;
        ticks_left = effect->ticks_left;
        effect->pos_z.v += effect->velocity_z.v;
        if (ticks_left > 0) {
            return;
        }
        effect->phase++;
        return;
    case FALLING_PARTICLE_FALL:
        effect->pos_x.v += effect->velocity_x.v;
        effect->tail.vx += (effect->velocity_x.w.i * 3) >> 2;
        effect->tail.vz += (effect->velocity_z.w.i * 3) >> 2;
        effect->pos_z.v += effect->velocity_z.v;
        surface_height = sample_terrain_surface_height(effect->pos_x.w.i, effect->pos_y.w.i, TERRAIN_FROM_TOP);
        if (surface_height > TERRAIN_NO_FLOOR) {
            if (effect->pos_z.w.i > 0) {
                effect->phase = FALLING_PARTICLE_END;
                return;
            }
        }
        if (surface_height >= effect->pos_z.w.i) {
            return;
        }
        effect->pos_z.w.i = surface_height;
        impact_effect = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (impact_effect != NULL) {
            SpriteSourceEntry *animation;

            impact_effect->update_callback = animate_random_color_impact;
            impact_body = NODE_BODY(impact_effect);
            impact_body->owner = effect->owner;
            register_node(impact_effect, project_sprite_chain);
            impact_sprite = impact_effect->sprite;
            impact_effect->position->x.v = effect->pos_x.v;
            impact_effect->position->y.v = effect->pos_y.v;
            impact_effect->position->z.v = effect->pos_z.v;
            impact_sprite->scale_x = impact_sprite->scale_y = 0x500;
            impact_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            if (rand() & 1) {
                animation = &rising_sprite_entries;
            } else {
                animation = &moving_sprite_entries;
            }
            impact_sprite->frame_entry = animation;
            impact_sprite->source = animation->source;
            impact_sprite->frame_index = 0;
            impact_sprite->frame_ticks = 0;
        }
        effect->phase++;
        return;
    case FALLING_PARTICLE_LAND:
        effect->tail.vx += (effect->velocity_x.w.i * 3) >> 2;
        tail_z = effect->tail.vz + ((effect->velocity_z.w.i * 3) >> 2);
        effect->tail.vz = tail_z;
        if (effect->pos_z.w.i < tail_z) {
            effect->tail.vz = effect->pos_z.w.i;
            effect->phase = FALLING_PARTICLE_END;
        }
        return;
    case FALLING_PARTICLE_END:
        NODE_MARK_REMOVE(effect);
        return;
    default:
        return;
    }
}

/* Writes the packed start and end colors into the line primitive. */
static __inline__ void init_line_colors(GradientLinePacket *line, u32 color0, u32 color1) {
    line->color0.word = color0;
    line->color1.word = color1;
}

/* Draw depth-sorted gradient lines for the linked nodes. This function also exists in the town as
 * draw_depth_sorted_gradient_lines (src/town/map/init_line_colors.c): the same source, linked into a dungeon bank. */
static s32 draw_gradient_line_chain(FallingParticleEffectBody *body, struct ObjectPosition *unused_position,
                                    struct SpriteFrameState *unused_sprite) {
    SVECTOR endpoint;
    s32 projection_param;
    s32 projection_flags;
    GameWork *game_work;
    GpuContext *render;
    GradientLinePacket *line;
    DR_MODE *draw_mode;
    ObjectNodeHeader *next_node;
    s16 start_depth;
    s16 mean_depth;
    s32 zero;

    game_work = &g_game_work;
    do {
        line = game_work->draw_buffer->packetCursor;
        game_work->draw_buffer->packetCursor = line + 1;
        init_line_colors(line, 0x202020, 0);
        SetLineG2(line);
        SetSemiTrans(line, GPU_SEMITRANS_ON);
        endpoint.vx = body->pos_x.w.i;
        endpoint.vy = body->pos_y.w.i;
        endpoint.vz = body->pos_z.w.i;
        start_depth = RotTransPers(&endpoint, &line->xy0, &projection_param, &projection_flags);
        mean_depth = (start_depth + RotTransPers(&body->tail, &line->xy1, &projection_param, &projection_flags)) >> 1;
        zero = 0;
        if ((u16)mean_depth < GPU_ORDER_DEPTH_LIMIT) {
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + mean_depth], line);
            render = game_work->draw_buffer;
            draw_mode = render->packetCursor;
            render->packetCursor = draw_mode + 1;
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(zero, BLEND_RATE_ADD, zero, zero) & 0xFFFF, NULL);
            addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + mean_depth], draw_mode);
        }
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node != NULL) {
            body = NODE_BODY(next_node);
            continue;
        }
        break;
    } while (1);
    return 0;
}

/* Animates a falling particle's impact in a new random color each update, keeps the spell marked alive and removes it
 * when done. */
static void animate_random_color_impact(struct FallingParticleImpactBody *action, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    FallingParticleFieldSpellBody *owner = action->owner;
    owner->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    sprite->color.c.r = (rand() & 0x7F) + 0x20;
    sprite->color.c.g = (rand() & 0x7F) + 0x20;
    sprite->color.c.b = (rand() & 0x7F) + 0x20;
    if (sprite->flags & SPRITE_ANIM_DONE) {
        ObjectFlagBlock *status = &object_flag_block;
        NODE_HEADER(action)->flags |= NODE_REMOVE;
        status->flags |= OBJECT_REMOVE_PENDING;
    }
}
