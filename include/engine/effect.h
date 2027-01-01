#ifndef ENGINE_EFFECT_H
#define ENGINE_EFFECT_H
struct ResourceTransitionBody;
struct ObjectPosition;
/* Visual effects, transitions and menu animation helpers. */

#include "common.h"
#include "engine/effect/data.h"
#include "engine/effect/fade_manager.h"
#include "engine/effect/screen_fade.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"

#define SCAN_EDGE_COUNT 4

/* Scan-line edge state init_polygon_edges fills for each polygon edge. */
typedef struct ScanEdge {
    s32 x;
    s32 error_dec;
    s32 error_inc;
    s32 remaining_y;
    s32 error;
    s32 x_inc;
    s32 start_y;
    s32 state;
    s32 remaining_x;
    s32 pad_24;
} ScanEdge;

/* ScanEdge.state controls when an edge contributes to a raster row. */
enum ScanEdgeState {
    SCAN_EDGE_INACTIVE = -1, /* Omit horizontal edges and retire edges after their last row */
    SCAN_EDGE_WAITING = 0, /* Wait until the scan reaches the top of this edge */
    SCAN_EDGE_ACTIVE = 1, /* Include this edge in the row bounds and advance its intersection */
};

/* Map cell vertex to be projected: x and y packed in one word, then z. */
typedef struct MapCellVertex {
    s32 xy;
    u16 z;
    u16 pad;
} MapCellVertex;

/* Shared 16-byte body prefix of the staged-motion and two fade children; owner is the controller
 * create_cd_cue_effect passes to each child's initialiser. */
struct Controller;
typedef struct CdCueEffectBody {
    struct Controller *owner;
    s16 state;
    s16 timer;
    u8 pad_08[2];
    s16 visual_index;
    s16 trigger;
} CdCueEffectBody;

/* CdCueEffectBody.visual_index selects a source from fade_effect_visual_table. */
#define CUE_FADE_VISUAL_COUNT 7 /* Finish after the last visual and wrap intermediate indexes within the table */

#include "shared/object_node.h"

/* Controller body of the cd cue effect (create_cd_cue_effect) and the children it creates; a child
 * that ends clears its slot and counts itself in finished. */
typedef struct Controller {
    s16 state;
    s16 timer;
    s16 attached;
    s16 finished;
    const CdCueSequenceFrame *script;
    ObjectNodeHeader *staged_motion_node; /* staged motion, init_arc_motion_sprite */
    ObjectNodeHeader *sine_motion_node; /* sine motion node, init_orbit_motion_sprite */
    ObjectNodeHeader *fade_in_out_node; /* fade in and out, init_fade_in_out_effect */
    ObjectNodeHeader *color_fade_node; /* colour fade, init_color_fade_effect */
    ObjectNodeHeader *cue_sequence_node; /* the cue sequence node (init_shaded_line_effect_sequence) */
} Controller;

/* Sprite sources the fade-in-out effect cycles through (seven retail pointers), indexed by its entry index. */
extern void *fade_effect_visual_table[CUE_FADE_VISUAL_COUNT];

struct Controller;
struct SineMotionBody;
struct ObjectNodeHeader;
struct AnimatedSelectionMenuBody;
struct MenuSelectionBody;
struct MenuDisplayNode;
struct ObjectNodeHeader;
struct CdCueSequenceBody;
struct ShadedLineEffectBody;

/* append_draw_mode_primitive.c */
void append_draw_mode_primitive(void);

/* begin_fade_out_intensity.c */
void begin_fade_out_intensity(void);

/* begin_fade_to_black.c */
void begin_fade_to_black(void);

/* clear_fade_manager.c */
void clear_fade_manager(void);

/* create_fade_manager_node.c */
void create_fade_manager_node(void);

/* create_cd_cue_effect.c */
void create_cd_cue_effect(void);

/* schedule_deferred_resource_transition.c */
void schedule_deferred_resource_transition(struct ResourceTransitionBody *body);

/* settle_selection_menu_row_rotations.c */
void settle_selection_menu_row_rotations(struct MenuSelectionBody *menu, struct ObjectPosition *position,
                                         struct MenuDisplayNode *gauge);

/* saved_menu_value.c */
void update_selection_menu_fade_out(struct MenuSelectionBody *effect, struct ObjectPosition *position,
                                    struct MenuDisplayNode *gauge);

/* fade_manager_step_black.c */
void fade_manager_step_black(FadeManagerBody *manager, struct ObjectPosition *unused_position,
                             SpriteFrameState *sprite);

/* fade_manager_step_out.c */
void fade_manager_step_out(FadeManagerBody *manager, struct ObjectPosition *unused_position, SpriteFrameState *sprite);

/* remove_fade_manager.c */
void remove_fade_manager(void);

/* has_tile_coordinate_pair.c */
s16 has_tile_coordinate_pair(u16 tile_x, u16 tile_y);

/* init_color_fade_effect.c */
void init_color_fade_effect(ObjectNodeHeader *object, struct Controller *owner);

/* init_fade_in_out_effect.c */
void init_fade_in_out_effect(ObjectNodeHeader *object, struct Controller *owner);

/* link_typed_list_node.c */
void link_typed_list_node(struct ObjectNodeHeader *anchor, struct ObjectNodeHeader *node);

/* dispatch_when_images_and_sound_ready.c */
struct ObjectNodeHeader *dispatch_when_images_and_sound_ready(struct ResourceTransitionBody *body);

/* play_timed_animation_sequence.c */
void play_timed_animation_sequence(struct CdCueSequenceBody *sequence);

/* ramp_fade_up_fast.c */
void ramp_fade_up_fast(FadeManagerBody *manager, struct ObjectPosition *unused_position, SpriteFrameState *sprite);

/* ramp_fade_up_slow.c */
void ramp_fade_up_slow(FadeManagerBody *manager, struct ObjectPosition *unused_position, SpriteFrameState *sprite);

/* actor_selection_menu.c */
void reorder_selection_menu_entries(struct AnimatedSelectionMenuBody *list);

/* mark_group_for_removal.c */
void mark_group_for_removal(struct ObjectNodeHeader *node);

/* ensure_selection_menu_and_register_draw.c */
struct ObjectNodeHeader *ensure_selection_menu_and_register_draw(struct ObjectNodeHeader *object);

/* init_shaded_line_effect.c */
void init_shaded_line_effect(struct ObjectNodeHeader *node, s16 entry_index);

/* init_polygon_edges.c */
s16 init_polygon_edges(SVECTOR *vertices, ScanEdge *edges, u16 *edge_count);

/* intersect_view_ray_with_depth_plane.c */
s16 intersect_view_ray_with_depth_plane(SVECTOR *start, SVECTOR *end, SVECTOR *intersection, s16 target_z);

/* relocate_resource_type_lists.c */
void relocate_map_geometry(u8 *data_base, s16 type_index);

/* sync_saved_view_vectors.c */
s32 sync_saved_view_vectors(void);

/* initialize_shared_sprite_fade_display.c */
void init_shared_sprite_fade_display(void);

/* start_selection_menu_opening.c */
void start_selection_menu_opening(struct MenuSelectionBody *menu, struct ObjectPosition *unused_position,
                                  struct MenuDisplayNode *unused_gauge);

/* tick_screen_fade_slots.c */
void tick_screen_fade_slots(void);

/* update_color_fade_effect.c */
void update_color_fade_effect(CdCueEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* update_fade_in_out_effect.c */
void update_fade_in_out_effect(CdCueEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* run_cd_effects_and_enter_town.c */
void run_cd_effects_and_enter_town(struct Controller *controller);

/* update_shaded_line_effect.c */
void update_shaded_line_effect(struct ShadedLineEffectBody *line, ObjectPosition *position, SpriteFrameState *sprite);

/* update_sine_motion_effect.c */
void update_sine_motion_effect(struct SineMotionBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* update_staged_motion_effect.c */
void update_staged_motion_effect(CdCueEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
void init_selection_menu_display(struct MenuSelectionBody *menu, s32 selection);
void set_selection_menu_context(struct MenuSelectionBody *menu, s32 selection);
void init_selection_menu_root_blocks(struct MenuSelectionBody *owner, struct MenuDisplayNode *gauge,
                                     MenuDisplayBlock *block, StorageVector *vector);

s32 compute_gauge_fill(ActorRecord *actor);

extern u8 color_fade_visual_data[0x10];

void release_selection_menu_object(ObjectNodeHeader *object);
void fade_color_to_gray(ItemMenuPart *part, s32 stop_at_gray);

/* The cue callbacks latch a signal in trigger until the receiving node consumes it. */
enum CueSignal {
    CUE_SIGNAL_CLEAR = 0, /* No cue is pending */
    CUE_SIGNAL_SET = 1, /* Request the next step of the matching cue effect */
};

#endif
