#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/node/registration.h"
/* Tinted actor sprite copies and their timed effect completion. */
#include "shared/entity.h"
#include "dungeon/effect/decrement_flagged_item_parameters.h"
#include "shared/object_flags.h"
#include "dungeon/system.h"

TintedSpriteActionEntry const dungeon_1966800_entry = decrement_flagged_item_parameters;
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"

/* Creates a tinted sprite copy at the actor's attachment offset, plays its sound, and waits for
   completion. */
void decrement_flagged_item_parameters(TintedSpriteCopySpell *action, ObjectPosition *saved_position)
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
    s32 timer;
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
    case 1:
        if ((*action->effect.context & 0x80) == 0) {
            return;
        }

        shared_data = primary_actor_record;
        action->ticks_left = 10;
        shared_data->unk_A4.halves.high--;
        (*(u8 *)&shared_data->unk_A8) = action->effect.spell_id;
        effect = allocate_list_node(0x312, &scene_object_list_anchor.next);
        if (effect != 0) {
            offset_part = owner->sprite;
            if (resolve_record_orientation_or_fallback((struct SpriteAttachmentEntry *)offset_part->source, offset_part, &offsets, 0) == 0) {
                offsets.vz = 0;
                offsets.vy = 0;
                offsets.vx = 0;
            }
            effect->update_callback = update_attached_sprite_burst;
            effect_work = NODE_BODY(effect);
            effect_work->parent = action;
            register_node(effect, project_sprite_chain);
            source_part = NODE_HEADER(owner_work)->sprite;
            effect_part = effect->sprite;
            effect_part->animation_resource = source_part->animation_resource;
            effect_part->flags = source_part->flags & 0x97FF;
            colors = source_part->frameTable;
            effect_part->frameTable = colors;
            color_index = ((g_game_work.view.camera_rotation.parts.viewAngle + owner_work->facing) + 0x100) >> 9;
            colors += color_index & 7;
            select_sprite_entry(effect_part, *colors, 0);
            effect_part->scale_y = ONE;
            effect_part->scale_x = ONE;
            effect_part->color.word = 0x80FF;
            effect_work = NODE_BODY(effect);
            effect_part->tpage_abr = 0x20;
            effect_part->clut -= 0x80;
            effect_part->flags |= 0xC;
            position = owner->position;
            effect_work->x.v = (position->x.v) + (offsets.vx << 16);
            position = owner->position;
            effect_work->y.v = (position->y.v) + (offsets.vy << 16);
            position = owner->position;
            effect_work->z.v = (position->z.v) + (offsets.vz << 16);
            {
                ObjectPosition *owner_position;
                ObjectPosition *effect_position;
                u16 coord_integer;
                owner_position = owner->position;
                effect_position = effect->position;
                coord_integer = ((u16)(owner_position->x.w.i));
                effect_work->origin_x = coord_integer;
                effect_position->x.w.i = coord_integer;
                owner_position = owner->position;
                effect_position = effect->position;
                coord_integer = ((u16)(owner_position->y.w.i));
                effect_work->origin_y = coord_integer;
                effect_position->y.w.i = coord_integer;
                owner_position = owner->position;
                effect_position = effect->position;
                coord_integer = ((u16)(owner_position->z.w.i));
                effect_work->origin_z = coord_integer;
                effect_position->z.w.i = coord_integer;
            }
            if (read_sound_mode_blocking_status(4) != 2) {
                event_code = 0x300;
            }
            else {
                event_code = 0x4300;
            }
            play_sound_if_enabled(event_code);
        }
        action->effect.phase++;
        return;
    case 2:
        if (((s32) (timer << 16)) > 0) {
            return;
        }

        action->ticks_left = 8;
        action->effect.phase++;
        return;
    case 3:
        if (((reference_tile_object.flags & 0x8000) == 0) && (((s32) (timer << 16)) >= 0)) {
            return;
        }

        action_flags = action->flags;
        if ((*((s16 *) &action->flags)) & 0x8000) {
            action->flags = action_flags & 0x7FFF;
            return;
        }
        shared_state = &g_dungeon_status;
        shared_state->active_actor = 0;
        shared_state->activity_counts.parts.pending_action_count--;
        NODE_HEADER(action)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
