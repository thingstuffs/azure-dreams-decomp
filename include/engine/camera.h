#ifndef ENGINE_CAMERA_H
#define ENGINE_CAMERA_H
/* Prototypes of the functions defined in src/engine/camera/. */

#include "common.h"

struct FixedPosition3D;
struct Vec3s;
struct ViewSlot;
struct CameraInterpolationBody;

/* The camera slot of its work words, by either member of their union: they start right after the callback word. */
static inline struct ViewSlot *view_slot_of_work(void *work) {
    return (struct ViewSlot *)((void **)work - 1);
}

/* initialize_three_component_interpolation.c */
void init_three_component_interpolation(struct CameraInterpolationBody *interpolation, s16 *target, s32 duration,
                                        s16 *current_values);

/* move_camera_to_reference_entity.c */
void move_camera_to_reference_entity(void);

/* map_fullwidth_character_to_glyph_byte.c */
u8 map_fullwidth_character_to_glyph_byte(s32 char_code);

/* move_view_record.c */
void move_view_record(struct ViewSlot *dst, struct ViewSlot *src);

enum CameraSlotPair { CAMERA_PAIR_POSITION = 0, CAMERA_PAIR_ROTATION = 1 };

/* queue_view_slot.c */
void queue_view_slot(int slot_selector);

/* restore_view_slot.c */
void restore_view_slot(s32 record_selector);

/* run_view_callbacks.c */
void run_view_callbacks(void);

/* run_view_slot_callback.c */
void run_view_slot_callback(struct ViewSlot *active, struct ViewSlot *queued, s32 slot_selector);

/* set_camera_targets.c */
void set_camera_targets(s16 *target_position, struct Vec3s *target_rotation, u16 duration);

/* set_camera_targets_packed.c */
void set_camera_targets_packed(struct FixedPosition3D *position, struct Vec3s *target_rotation, u32 duration);

/* reset_camera_to_default_view.c */
void reset_camera_to_default_view(void);

/* reset_to_title_on_select_start_hold.c */
int reset_to_title_on_select_start_hold(void);

/* Data declarations. */
extern s32 camera_default_origin_tail;
extern s32 camera_default_origin_xy;
extern s32 camera_default_rotation_tail;
extern s32 camera_default_rotation_xy;
extern short reset_combo_hold_ticks;
extern short reset_combo_armed;

#include "shared/vec3s.h"
void project_vector_by_view_angle(Vec3s *input, Vec3s *output);
#endif
