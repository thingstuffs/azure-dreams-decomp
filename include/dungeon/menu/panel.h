#ifndef DUNGEON_ENGINE_ENTITY_PANEL_H
#define DUNGEON_ENGINE_ENTITY_PANEL_H
#include "common.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"

struct SpriteFrameState;

/* Per-object countdown and selected palette-row offset for entity panels. */
typedef struct EntityPanelObjectBody {
    s16 ticks_remaining;
    s16 palette_row_offset;
} EntityPanelObjectBody;

/* Phase timing and the map cell's height for the installed panel-motion update. */
typedef struct TimedPanelMotionBody {
    s16 *tile_height;
    s16 phase;
    s16 ticks_left;
    u8 pad_08[6];
    s16 heading;
} TimedPanelMotionBody;

void animate_floor_exit_platform(TimedPanelMotionBody *animation, ObjectPosition *motion);

/* Countdown initialized by create_sprite_chain_effect. */
typedef struct SpriteChainEffectBody {
    /* PAD: Bytes 0x00-0x05 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal, made by a direct call. */
    u8 pad_00[6];
    s16 ticks_left;
} SpriteChainEffectBody;

void update_sprite_chain_countdown(SpriteChainEffectBody *counter, ObjectPosition *position, struct SpriteFrameState *sprite);

#include "engine/scene.h"

/* Top bit of an address in FloatingNumberWidget.slots. build_item_icon_and_name_widget stores its two lists of glyphs
 * without it: when the widget has faded out, update_floating_number_widget_fade calls noop_release_notification for the entries
 * that lack it, an empty routine in this game. The drawer puts the bit on its own copy of the address, never in the slot. */
#define WIDGET_SLOT_NOT_RELEASED 0x80000000

/* Body of the floating number / icon widget (allocate_list_node flags 0x12): build_hud_button_label_widget and
 * build_item_icon_and_name_widget create it, install update_floating_number_widget_fade and register
 * transform_linked_quad_batches, which reads the first three members as its batch head. */
typedef struct FloatingNumberWidget {
    CommandSlot **command_list;
    u32 *tint_list;
    u16 projection_mode;
    s16 x;
    s16 y;
    u8 pad0E[2];
    u32 box_color0;
    u32 box_color1;
    u32 box_color2;
    u32 box_color3;
    s16 fade_state; /* HUD_FADE_IN, then HUD_FADE_HOLD; HUD_FADE_OUT once the dismiss predicate holds */
    s16 fade_steps; /* frames left in the current fade; the updater divides the remaining scale and brightness by it */
    s16 dismiss_predicate_id; /* index into hud_widget_fade_predicates */
    u16 fade_in_delay; /* frames before the fade-in starts */
    CommandSlot *text_buffers[4]; /* text records of the widget (the first from allocate_text_record_buffer); the updater marks each nonzero one for removal */
    u32 tints[6]; /* One tint per slot, starting with the icon when present. */
    CommandSlot *slots[6]; /* Up to five linked entries and the cleared terminating slot. */
} FloatingNumberWidget;

typedef struct FloatingNumberWidgetNode {
    ObjectNodeHeader header;
    FloatingNumberWidget body;
} FloatingNumberWidgetNode;

void update_floating_number_widget_fade(FloatingNumberWidget *effect, ObjectPosition *unused_position, struct SpriteFrameState *render_arg);

/* Frame commands of the actor status panel: create_actor_status_panel stores them as the first entry of the
 * command list that transform_linked_quad_batches walks (QuadBatch.commands points to lists of CommandSlot). */
extern CommandSlot actor_status_panel_frame_records[];

CommandSlot *allocate_text_record_buffer(void);
void cycle_dungeon_palette_row(EntityPanelObjectBody *body);

#endif
