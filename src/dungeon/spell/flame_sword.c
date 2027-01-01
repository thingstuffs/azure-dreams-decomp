#include "common.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
#include "shared/dungeon_sprite_data.h"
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
#include "shared/tile_object.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "engine/scene.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/spell/flame_sword.h"
#include "dungeon/system.h"
#include "slus.h"

/* The spell Flame Sword: a tinted copy of the caster's sprite is drawn over the caster and goes to the point where
 * the player's sprite holds its attachment, throwing particles on the way. The other routines are that copy and its
 * particles. */

/* SpellEffectHeader.phase of update_flame_sword_spell. */
enum CasterCopyPhase {
    CASTER_COPY_BEGIN = 0,
    CASTER_COPY_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the burst */
    CASTER_COPY_DELAY = 2, /* ten ticks */
    CASTER_COPY_WAIT_PARTS = 3, /* wait up to eight ticks while the player is visible, then check for live parts */
};

enum {
    ATTACHED_BURST_PRIME = 0,
    ATTACHED_BURST_TRACK = 1,
    ATTACHED_BURST_SETTLE_AT_HALF = 2,
    ATTACHED_BURST_EMIT_UPWARD = 3
};

/* The entry pointer, the first word of the bank. */
void (*const flame_sword_entry)(TintedSpriteCopySpell *, ObjectPosition *) = update_flame_sword_spell;

static void update_attached_sprite_burst(AttachedSpriteBurst *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite);

static void update_drifting_effect(DriftingEffect *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* Runs a spell that shows a tinted copy of the caster's sprite with a CD cue and ends when its parts are gone. */
void update_flame_sword_spell(TintedSpriteCopySpell *action, ObjectPosition *saved_position) {
    ActorRecord *caster;
    ObjectNodeHeader *owner;
    ObjectNodeHeader *effect;
    SpriteFrameState *burst_sprite;
    SpriteFrameState *attachment_sprite;
    SpriteFrameState *caster_sprite;
    ObjectPosition *caster_pos;
    ActorRecord *player;
    AttachedSpriteBurst *effect_work;
    DungeonGlobalStatus *shared_state;
    SVECTOR offsets;
    s32 state;
    s16 timer;
    u16 spell_flags;
    s32 sound_command;
    s32 view_direction;
    u8 *direction_frames;
    timer = action->ticks_left - 1;
    caster = action->effect.caster;
    state = action->effect.phase;
    owner = NODE_HEADER(caster);
    action->ticks_left = timer;
    switch (state) {
    case CASTER_COPY_BEGIN:
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = NULL;

        saved_position->x.v = owner->position->x.v;
        saved_position->y.v = owner->position->y.v;
        saved_position->z.v = owner->position->z.v;
        action->effect.phase++;
    /* fallthrough */
    case CASTER_COPY_WAIT_RELEASE:
        if ((*action->effect.context & ACTION_SPELL_RELEASED) == 0) {
            return;
        }

        player = primary_actor_record;
        action->ticks_left = 10;
        player->action_data.halves.high--;
        player->tail.player.attack_spell_id = action->effect.spell_id;
        effect = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect != NULL) {
            ObjectPosition *owner_position;
            ObjectPosition *effect_position;
            u16 coord_integer;

            attachment_sprite = owner->sprite;
            if (get_sprite_attachment_offset(attachment_sprite->source, attachment_sprite, &offsets, 0) == NULL) {
                offsets.vx = offsets.vy = offsets.vz = 0;
            }
            effect->update_callback = update_attached_sprite_burst;
            effect_work = NODE_BODY(effect);
            effect_work->parent = action;
            register_node(effect, project_sprite_chain);
            caster_sprite = NODE_HEADER(caster)->sprite;
            burst_sprite = effect->sprite;
            burst_sprite->animation_resource = caster_sprite->animation_resource;
            burst_sprite->flags = caster_sprite->flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_PAUSED));
            direction_frames = caster_sprite->frameTable;
            burst_sprite->frameTable = direction_frames;
            view_direction =
                ((g_game_work.view.camera_rotation.parts.viewAngle + caster->creature.facing) + ANGLE_STEP / 2) >>
                DIRECTION_SHIFT;
            direction_frames += view_direction & DIRECTION_MASK;
            select_sprite_entry(burst_sprite, *direction_frames, 0);
            burst_sprite->scale_x = burst_sprite->scale_y = ONE;
            burst_sprite->color.word = 0x80FF;
            effect_work = NODE_BODY(effect);
            burst_sprite->tpage_abr = BLEND_ADD;
            burst_sprite->clut -= CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            burst_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            caster_pos = owner->position;
            effect_work->x.v = caster_pos->x.v + (offsets.vx << 16);
            caster_pos = owner->position;
            effect_work->y.v = caster_pos->y.v + (offsets.vy << 16);
            caster_pos = owner->position;
            effect_work->z.v = caster_pos->z.v + (offsets.vz << 16);
            owner_position = owner->position;
            effect_position = effect->position;
            coord_integer = owner_position->x.w.i;
            effect_work->origin_x = coord_integer;
            effect_position->x.w.i = coord_integer;
            owner_position = owner->position;
            effect_position = effect->position;
            coord_integer = owner_position->y.w.i;
            effect_work->origin_y = coord_integer;
            effect_position->y.w.i = coord_integer;
            owner_position = owner->position;
            effect_position = effect->position;
            coord_integer = owner_position->z.w.i;
            effect_work->origin_z = coord_integer;
            effect_position->z.w.i = coord_integer;
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
                sound_command = AUDIO_PLAY_CD_CUE;
            } else {
                sound_command = AUDIO_RESUME_CD;
            }
            play_sound_if_enabled(sound_command);
        }
        action->effect.phase++;
        return;
    case CASTER_COPY_DELAY:
        if (timer > 0) {
            return;
        }

        action->ticks_left = 8;
        action->effect.phase++;
        return;
    case CASTER_COPY_WAIT_PARTS:
        if (((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) && (timer >= 0)) {
            return;
        }

        spell_flags = action->flags;
        if ((s16)action->flags & SPELL_PART_ALIVE) {
            action->flags = spell_flags & ~SPELL_PART_ALIVE;
            return;
        }
        shared_state = &g_dungeon_status;
        shared_state->active_actor = NULL;
        shared_state->activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(action);
    }
}

static void update_attached_sprite_burst(AttachedSpriteBurst *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    SVECTOR offset;
    int last_particle = -1;
    int shift, burst, i;
    void *command;
    ObjectNodeHeader *node;
    DriftingEffect *child;
    SpriteFrameState *particle;

    effect->ticks++;
    effect->parent->flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    switch (effect->phase) {
    case ATTACHED_BURST_PRIME:
        effect->phase++;
        break;
    case ATTACHED_BURST_TRACK:
        last_particle = (effect->ticks >> 1) + 5;
        if (sprite->scale_y >= 0x140) {
            sprite->scale_x = sprite->scale_y -= 0x140;
        }
        if (get_sprite_attachment_offset(reference_tile_object.source,
                                         &reference_tile_object, &offset, 0)) {
            int ticks = effect->ticks;
            effect->x.v += (offset.vx + view_reference_entity.x.w.i - effect->x.w.i) << 14;
            effect->y.v += (offset.vy + view_reference_entity.y.w.i - effect->y.w.i) << 14;
            effect->z.v += (offset.vz + view_reference_entity.z.w.i - effect->z.w.i) << 14;
            effect->z.v -= rsin((ticks << 11) / 10) << 9;
            position->x = effect->x;
            position->y = effect->y;
            position->z = effect->z;
            sprite->color.c.r -= sprite->color.c.r >> 1;
            sprite->color.c.g -= sprite->color.c.g >> 1;
        } else {
            position->x.v += (effect->x.v - position->x.v) >> 1;
            position->y.v += (effect->y.v - position->y.v) >> 1;
            position->z.v += (effect->z.v - position->z.v) >> 1;
        }
        if (effect->ticks >= 10) {
            effect->phase++;
        }
        break;
    case ATTACHED_BURST_SETTLE_AT_HALF:
        if (sprite->scale_y >= ONE * 5 / 8) {
            sprite->scale_x = sprite->scale_y -= ONE / 8;
        } else {
            sprite->scale_x = sprite->scale_y = ONE / 2;
        }
        last_particle = 9;
        if (get_sprite_attachment_offset(reference_tile_object.source,
                                         &reference_tile_object, &offset, 0)) {
            effect->x.v += (offset.vx + view_reference_entity.x.w.i - effect->x.w.i) << 15;
            effect->y.v += (offset.vy + view_reference_entity.y.w.i - effect->y.w.i) << 15;
            effect->z.v += (offset.vz + view_reference_entity.z.w.i - effect->z.w.i) << 15;
            sprite->color.c.r -= sprite->color.c.r >> 1;
            sprite->color.c.g -= sprite->color.c.g >> 1;
        }
        if (effect->ticks >= 12) {
            effect->phase++;
        }
        break;
    case ATTACHED_BURST_EMIT_UPWARD:
        last_particle = 10;
        if (get_sprite_attachment_offset(reference_tile_object.source,
                                         &reference_tile_object, &offset, 0)) {
            effect->x.v += (offset.vx + view_reference_entity.x.w.i - effect->x.w.i) << 15;
            effect->y.v += (offset.vy + view_reference_entity.y.w.i - effect->y.w.i) << 15;
            effect->z.v += (offset.vz + view_reference_entity.z.w.i - effect->z.w.i) << 15;
        }
        if (primary_actor_record->creature.target && effect->ticks >= 25) {
            for (i = 3; i >= 0; i--) {
                node = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (node) {
                    node->update_callback = update_drifting_effect;
                    register_node(node, project_sprite_chain);
                    particle = node->sprite;
                    child = NODE_BODY(node);
                    child->parent = effect->parent;
                    node->position->x.w.i = effect->x.w.i + (rand() & 63) - 32;
                    node->position->y.w.i = effect->y.w.i + (rand() & 63) - 32;
                    node->position->z.w.i = effect->z.w.i - rand() % 96;
                    particle->scale_x = particle->scale_y = ONE;
                    particle->tpage_abr = BLEND_ADD_QUARTER;
                    particle->frame_entry = effect_sprite_sources;
                    particle->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    particle->source = effect_sprite_sources[EFFECT_SPRITE_DEFAULT].source;
                    particle->frame_index = 0;
                    particle->frame_ticks = 0;
                    particle->color.word = COLOR_NEUTRAL;
                }
            }
        }
        if (effect->ticks >= 28) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }
    shift = 10;
    if (effect->phase != ATTACHED_BURST_EMIT_UPWARD) {
        shift = 12;
    }
    burst = effect->ticks >= 18 && effect->ticks < 22;
    for (i = last_particle + burst * 4; i >= 0; i--) {
        node = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (node) {
            node->update_callback = update_drifting_effect;
            register_node(node, project_sprite_chain);
            particle = node->sprite;
            child = NODE_BODY(node);
            child->parent = effect->parent;
            node->position->x.v = effect->x.v + (((rand() & 1023) - 511) << (shift + burst));
            node->position->y.v = effect->y.v + (((rand() & 1023) - 511) << (shift + burst));
            node->position->z.v =
                effect->z.v +
                (((rand() & 1023) - 511) << (effect->phase == ATTACHED_BURST_EMIT_UPWARD ? shift + 1 : shift - 1));
            if (effect->phase != ATTACHED_BURST_EMIT_UPWARD) {
                node->position->velocity_z.v = 0;
            } else {
                node->position->velocity_z.v = -0x80000 - rand() * 8;
            }
            particle->scale_x = ONE + (burst << 10);
            particle->scale_y = effect->phase == ATTACHED_BURST_EMIT_UPWARD ? 0x15e0 + (burst << 10) : ONE;
            particle->tpage_abr = BLEND_ADD_QUARTER;
            particle->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            particle->frame_entry = &secondary_sprite;
            command = secondary_sprite.source;
            particle->frame_index = 0;
            particle->frame_ticks = 0;
            particle->color.word = 0x4040c0;
            particle->source = command;
        }
    }
}

/* The selector-52 burst installs this callback and links each child to its action. */
static void update_drifting_effect(DriftingEffect *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += position->velocity_z.v;
    effect->parent->flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        ObjectFlagBlock *status = &object_flag_block;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        status->flags |= OBJECT_REMOVE_PENDING;
    }
}
