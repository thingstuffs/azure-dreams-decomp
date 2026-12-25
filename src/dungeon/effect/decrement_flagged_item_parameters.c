#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/node/registration.h"
/* Tinted actor sprite copies and their timed effect completion. */
#include "shared/entity.h"
#include "dungeon/effect/decrement_flagged_item_parameters.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "dungeon/system.h"

TintedSpriteActionEntry const dungeon_1966800_entry = update_caster_sprite_copy_spell;
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"

/* Creates a tinted sprite copy at the actor's attachment offset, plays its sound, and waits for
   completion. */
void update_caster_sprite_copy_spell(TintedSpriteCopySpell *action, ObjectPosition *saved_position)
{
    ActorRecord *owner_work;
    ObjectNodeHeader *owner;
    ObjectNodeHeader *effect;
    SpriteFrameState *effect_part;
    SpriteFrameState *offset_part;
    SpriteFrameState *source_part;
    ObjectPosition *position;
    ActorRecord *shared_data;
    AttachedSpriteBurst *effect_work;
    DungeonGlobalStatus *shared_state;
    SVECTOR offsets;
    s32 state;
    s16 timer;
    u16 action_flags;
    s32 event_code;
    s32 color_index;
    u8 *colors;
    timer = action->ticks_left - 1;
    owner_work = action->effect.caster;
    state = action->effect.phase;
    owner = NODE_HEADER(owner_work);
    action->ticks_left = timer;
    switch (state) {
    case 0:
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = 0;

        saved_position->x.v = owner->position->x.v;
        saved_position->y.v = owner->position->y.v;
        saved_position->z.v = owner->position->z.v;
        action->effect.phase++;
    /* fallthrough */
    case 1:
        if ((*action->effect.context & 0x80) == 0) {
            return;
        }

        shared_data = primary_actor_record;
        action->ticks_left = 10;
        shared_data->action_data.halves.high--;
        shared_data->tail.player.attack_spell_id = action->effect.spell_id;
        effect = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (effect != 0) {
            ObjectPosition *owner_position;
            ObjectPosition *effect_position;
            u16 coord_integer;

            offset_part = owner->sprite;
            if (resolve_record_orientation_or_fallback(offset_part->source, offset_part, &offsets, 0) == 0) {
                offsets.vx = offsets.vy = offsets.vz = 0;
            }
            effect->update_callback = update_attached_sprite_burst;
            effect_work = NODE_BODY(effect);
            effect_work->parent = action;
            register_node(effect, project_sprite_chain);
            source_part = NODE_HEADER(owner_work)->sprite;
            effect_part = effect->sprite;
            effect_part->animation_resource = source_part->animation_resource;
            effect_part->flags = source_part->flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_PAUSED));
            colors = source_part->frameTable;
            effect_part->frameTable = colors;
            color_index = ((g_game_work.view.camera_rotation.parts.viewAngle + owner_work->facing) + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
            colors += color_index & DIRECTION_MASK;
            select_sprite_entry(effect_part, *colors, 0);
            effect_part->scale_x = effect_part->scale_y = ONE;
            effect_part->color.word = 0x80FF;
            effect_work = NODE_BODY(effect);
            effect_part->tpage_abr = BLEND_ADD;
            effect_part->clut -= CLUT_ROWS(2);
            effect_part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            position = owner->position;
            effect_work->x.v = position->x.v + (offsets.vx << 16);
            position = owner->position;
            effect_work->y.v = position->y.v + (offsets.vy << 16);
            position = owner->position;
            effect_work->z.v = position->z.v + (offsets.vz << 16);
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
            if (read_sound_mode_blocking_status(4) != 2) {
                event_code = AUDIO_PLAY_CD_CUE;
            }
            else {
                event_code = AUDIO_RESUME_CD;
            }
            play_sound_if_enabled(event_code);
        }
        action->effect.phase++;
        return;
    case 2:
        if (timer > 0) {
            return;
        }

        action->ticks_left = 8;
        action->effect.phase++;
        return;
    case 3:
        if (((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) && (timer >= 0)) {
            return;
        }

        action_flags = action->flags;
        if ((s16)action->flags & 0x8000) {
            action->flags = action_flags & 0x7FFF;
            return;
        }
        shared_state = &g_dungeon_status;
        shared_state->active_actor = 0;
        shared_state->activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(action);
    }
}
