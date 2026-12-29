#include "shared/sprite_frame_state.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/actor/position.h"
#include "slus.h"
#include "slus/display_commands.h"

enum { STATUS_PANEL_TEXT_BUFFERS = 4 };


/* The pulse of the status panel, from ActorStatusPanel.frame_count. */
enum StatusPulseMask {
    /* The low HP or MP warning reverses its brightness change halfway through a 32-frame pulse */
    STATUS_PULSE_HALF = 0x10,
    /* Keep the low five frame bits to repeat the low HP and MP warning pulse every 32 frames */
    STATUS_PULSE_MASK = 0x1F,
};

/* Updates a familiar's status panel: flashes low HP and MP, keeps it above the familiar and removes it once the
 * familiar is no longer the selected one. */
void update_familiar_status_panel(ActorStatusPanel *panel, ObjectPosition *position, SpriteFrameState *anim_state) {
    ObjectPosition *source;
    s32 z_adjustment;
    u16 frame_count;
    s32 base_phase;
    s16 phase;
    s32 reflected_phase;
    SpriteColor *color;
    ActorRecord *actor;
    s32 mode;

    frame_count = panel->frame_count;
    color = panel->tint_list;
    actor = panel->actor;
    base_phase = frame_count & STATUS_PULSE_MASK;
    phase = base_phase;
    if (frame_count & STATUS_PULSE_HALF) {
        reflected_phase = -base_phase & STATUS_PULSE_MASK;
        phase = reflected_phase;
        if (reflected_phase == 0) {
            phase = STATUS_PULSE_HALF;
        }
    }

    color++;
    if (actor->creature.max_hp /
        ((actor->creature.level >> 1) + 2) >=
        actor->creature.hp) {
        color->c.r = -0x80 - phase * 8;
        color->c.g = color->c.b = 0x10;
    }

    color++;
    if (actor->creature.mp < 10) {
        color->c.r = -0x80 - phase * 8;
        color->c.g = color->c.b = 0x10;
    }

    mode = panel->mode;
    panel->frame_count++;
    switch (mode) {
    case 0:
    {
        u16 anim_offset = anim_state->angle_y;
        if (anim_offset != 0) {
            anim_state->angle_y = anim_offset + 0x80;
        }
        if (dungeon_player_actor->selected_familiar !=
            panel->actor) {
            panel->mode++;
        }
        anim_state->frame_index = 0;
    }
        break;
    case 1:
    {
        s16 signed_offset = anim_state->angle_y;
        u16 anim_offset = anim_state->angle_y;
        if (signed_offset >= -0x3FF) {
            anim_state->angle_y = anim_offset - 0x100;
            anim_state->frame_index = 0;
        } else {
            s32 entry_index;

            noop_release_notification(&panel->commands[3]->part);
            for (entry_index = 0; entry_index < STATUS_PANEL_TEXT_BUFFERS; entry_index++) {
                CommandSlot *entry = panel->text_buffers[entry_index];
                if (entry != 0) {
                    NODE_MARK_REMOVE(entry);
                }
            }
            NODE_MARK_REMOVE(panel);
            return;
        }
    }
        break;
    default:
        anim_state->frame_index = 0;
    }
    source = NODE_HEADER(actor)->position;
    position->x.w.i = source->x.w.i;
    position->y.w.i = source->y.w.i;
    z_adjustment = entity_height_offsets[actor->creature.species] + 0x50;
    position->z.w.i = source->z.w.i - z_adjustment;
}
