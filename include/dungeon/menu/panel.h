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

void advance_timed_panel_motion(TimedPanelMotionBody *animation, ObjectPosition *motion);

/* Countdown initialized by create_sprite_chain_effect. */
typedef struct SpriteChainEffectBody {
    /* PAD: Bytes 0x00-0x05 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal, made by a direct call. */
    u8 pad_00[6];
    s16 ticks_left;
} SpriteChainEffectBody;

void update_sprite_chain_countdown(SpriteChainEffectBody *counter, ObjectPosition *position, struct SpriteFrameState *sprite);

#include "engine/scene.h"

/* UNION: The label builders fill one buffer with twelve-byte display commands of several kinds: glyph parts, a
 * shaded box with the slot of its other corner colors, and the draw mode that ends the list. */
typedef union TextCommandSlot {
    SpritePartTexture part;
    ColorCommand box;
    PacketColorWords corner_colors;
    DrawModeCommand draw_mode;
} TextCommandSlot;

/* Body of the floating number / icon widget (allocate_list_node flags 0x12): build_floating_number_widget and
 * build_owned_floating_number_widget create it, install update_fading_effect_scale and register
 * transform_linked_quad_batches, which reads the first three members as its batch head. */
typedef struct FloatingNumberWidget {
    void **command_list;
    u32 *tint_list;
    u16 projection_mode;
    s16 field0A;
    s16 field0C;
    u8 pad0E[2];
    u32 box_color0;
    u32 box_color1;
    u32 box_color2;
    u32 box_color3;
    s16 fade_state; /* HUD_FADE_IN, then HUD_FADE_HOLD; HUD_FADE_OUT once the dismiss predicate holds */
    s16 fade_steps; /* frames left in the current fade; the updater divides the remaining scale and brightness by it */
    s16 dismiss_predicate_id; /* index into hud_widget_fade_predicates */
    u16 fade_in_delay; /* frames before the fade-in starts */
    void *text_buffers[4]; /* text records of the widget (the first from allocate_text_record_buffer); the updater marks each nonzero one for removal */
    u32 tints[6]; /* One tint per slot, starting with the icon when present. */
    void *slots[6]; /* Up to five linked entries and the cleared terminating slot. */
} FloatingNumberWidget;

typedef struct FloatingNumberWidgetNode {
    ObjectNodeHeader header;
    FloatingNumberWidget body;
} FloatingNumberWidgetNode;

void update_fading_effect_scale(FloatingNumberWidget *effect, ObjectPosition *unused_position, struct SpriteFrameState *render_arg);

/* Frame commands of the actor status panel: create_actor_status_panel stores them as the first entry of the
 * command list that transform_linked_quad_batches walks (QuadBatch.commands is DisplayCommand **). */
extern DisplayCommand actor_status_panel_frame_records[];

TextCommandSlot *allocate_text_record_buffer(void);
void cycle_dungeon_palette_row(EntityPanelObjectBody *body);

#endif
