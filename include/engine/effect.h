#ifndef ENGINE_EFFECT_H
#define ENGINE_EFFECT_H
struct ResourceTransitionBody;
struct ObjectPosition;
/* Prototypes of the functions defined in src/engine/effect/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "engine/effect/data.h"
#include "engine/effect/fade_manager.h"
#include "engine/effect/screen_fade.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"

/* Scan-line edge state init_polygon_edges fills for each polygon edge. */
typedef struct ScanEdge {
    s32 x;
    s32 error_dec;
    s32 error_inc;
    s32 remaining;
    s32 error;
    s32 x_inc;
    s32 start_y;
    s32 state;
    s32 height;
    s32 pad_24;
} ScanEdge;

/* Projected map cell vertex: the packed screen xy word, then the depth word. */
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
    s16 index;
    s16 completion;
} CdCueEffectBody;

#include "shared/object_node.h"
typedef struct CdCueEffectNode {
    ObjectNodeHeader header;
    CdCueEffectBody body;
} CdCueEffectNode;

/* Controller body of the cd cue effect (create_cd_cue_effect) and the children it creates; a child
 * that ends clears its slot and counts itself in finished. */
typedef struct Controller {
    s16 state;
    s16 timer;
    s16 attached;
    s16 finished;
    CdCueVisualStep *script;
    CdCueEffectNode *child0; /* staged motion, init_arc_motion_sprite */
    ObjectNodeHeader *child1; /* sine motion node, init_orbit_motion_sprite */
    CdCueEffectNode *child2; /* fade in and out, init_fade_in_out_effect */
    CdCueEffectNode *child3; /* colour fade, init_color_fade_effect */
    ObjectNodeHeader *group; /* the cue sequence node (init_shaded_line_effect_sequence) */
} Controller;


/* Sprite sources the fade-in-out effect cycles through (seven retail pointers), indexed by its entry index. */
extern void *fade_effect_visual_table[7];

struct ColorState800517CC;
struct Controller;
struct EffectState800517CC;
struct ObjectNodeHeader;
struct AnimatedSelectionMenuBody;
struct MenuSelectionBody;
struct CardDisplayNode;
struct ObjectNodeHeader;
struct S_80051E94;
struct CdCueSequenceBody;
struct ShadedLineEffectBody;
struct VecState800517CC;

/* append_draw_mode_primitive.c */
void append_draw_mode_primitive(void);

/* begin_fade_out_intensity.c */
void begin_fade_out_intensity(void);

/* begin_fade_to_black.c */
void begin_fade_to_black(void);

/* clear_fade_manager.c */
void clear_fade_manager(void);

/* create_callback_node.c */
void create_marked_callback_node(void);

/* create_cd_cue_effect.c */
void create_cd_cue_effect(void);

/* create_deferred_resource_transition_task.c */
void schedule_deferred_resource_transition(struct ResourceTransitionBody *object);

/* decay_gauge_counters.c */
void decay_gauge_counters(struct MenuSelectionBody *object, struct ObjectPosition *position, struct CardDisplayNode *gauge);

/* fade_effect_parts.c */
void fade_effect_parts(struct MenuSelectionBody *effect, struct ObjectPosition *position, struct CardDisplayNode *gauge);

/* fade_manager_step_black.c */
void fade_manager_step_black(FadeManagerBody *manager, struct ObjectPosition *unused_state, SpriteFrameState *fade_state);

/* fade_manager_step_out.c */
void fade_manager_step_out(FadeManagerBody *manager, struct ObjectPosition *unused, SpriteFrameState *data);

/* flag_fade_manager_dirty.c */
void flag_fade_manager_dirty(void);

/* has_tile_coordinate_pair.c */
s32 has_tile_coordinate_pair(s32 first_value, s32 second_value);

/* init_color_fade_effect.c */
void init_color_fade_effect(CdCueEffectNode *object, struct Controller *context);

/* init_fade_in_out_effect.c */
void init_fade_in_out_effect(CdCueEffectNode *object, struct Controller *owner);

/* link_typed_list_node.c */
void link_typed_list_node(struct ObjectNodeHeader *anchor, struct ObjectNodeHeader *node);

/* dispatch_after_controller_release.c */
void *dispatch_after_controller_release(void *data);

/* play_timed_animation_sequence.c */
void play_timed_animation_sequence(struct CdCueSequenceBody *sequence);

/* ramp_fade_up_fast.c */
void ramp_fade_up_fast(FadeManagerBody *manager, struct ObjectPosition *unused, SpriteFrameState *state);

/* ramp_fade_up_slow.c */
void ramp_fade_up_slow(FadeManagerBody *manager, struct ObjectPosition *unused, SpriteFrameState *state);

/* reorder_selection_menu_entries.c */
void reorder_selection_menu_entries(struct AnimatedSelectionMenuBody *list);

/* mark_group_for_removal.c */
void mark_group_for_removal(struct ObjectNodeHeader *node);

/* resolve_animated_selection_menu.c */
struct ObjectNodeHeader *ensure_selection_menu_and_register_draw(struct ObjectNodeHeader *object);

/* init_shaded_line_effect.c */
void init_shaded_line_effect(struct ObjectNodeHeader *node, s16 entry_index);

/* init_polygon_edges.c */
s32 init_polygon_edges(SVECTOR *vertex_data, ScanEdge *edges, u16 *edge_count);

/* shallow.c */
s16 intersect_view_ray_with_depth_plane(SVECTOR *start, SVECTOR *end, SVECTOR *result, s16 target_z);

/* relocate_resource_type_lists.c */
void relocate_resource_type_lists(u8 *data_base, s16 type_index);

/* sync_saved_view_vectors.c */
s32 sync_saved_view_vectors(void);

/* set_destination_flag_from_source.c */
void initialize_shared_sprite_fade_display(void);

/* start_gauge_ramp.c */
void start_gauge_ramp(struct MenuSelectionBody *obj);

/* tick_screen_fade_slots.c */
void tick_screen_fade_slots(void);

/* update_color_fade_effect.c */
void update_color_fade_effect(CdCueEffectBody *effect, ObjectPosition *unused_1, SpriteFrameState *color, void *unused_3);

/* update_fade_in_out_effect.c */
void update_fade_in_out_effect(CdCueEffectBody *state, ObjectPosition *unused_arg, SpriteFrameState *visual);

/* update_scene_effect_controller.c */
void update_scene_effect_controller(struct Controller *controller);

/* update_shaded_line_effect.c */
void update_shaded_line_effect(struct ShadedLineEffectBody *line, ObjectPosition *position, SpriteFrameState *entity);

/* update_sine_motion_effect.c */
void func_800517CC(struct EffectState800517CC *effect, struct VecState800517CC *motion, SpriteFrameState *color);
void update_sine_motion_effect(struct EffectState800517CC *effect, ObjectPosition *motion, SpriteFrameState *color);

/* update_staged_motion_effect.c */
void update_staged_motion_effect(CdCueEffectBody *obj, ObjectPosition *position, SpriteFrameState *flags);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
void init_gauge_object(struct MenuSelectionBody *object, void *context);
void init_gauge_blocks(struct MenuSelectionBody *owner, struct CardDisplayNode *object, MenuDisplayBlock *primary_data, DisplayPositionWords *vector);

s32 calc_gauge_fill(ActorRecord *state);

extern u8 color_fade_visual_data[0x10];

void release_selection_menu_object(ObjectNodeHeader *object);
#endif
