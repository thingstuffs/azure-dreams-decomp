#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/node/registration.h"
/* Tinted actor sprite copies and their timed effect completion. */
#include "shared/entity.h"
#include "dungeon/spell/flame_sword/update_flame_sword_spell.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/system.h"

TintedSpriteActionEntry const flame_sword_entry = update_flame_sword_spell;
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"

/* SpellEffectHeader.phase of update_caster_sprite_copy_spell. */
enum CasterCopyPhase {
    CASTER_COPY_BEGIN = 0,
    CASTER_COPY_WAIT_RELEASE = 1, /* wait until the caster lets the spell go, then create the burst */
    CASTER_COPY_DELAY = 2, /* ten ticks */
    CASTER_COPY_WAIT_PARTS = 3, /* eight ticks, then until no part is left, then remove */
};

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
