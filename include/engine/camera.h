#ifndef ENGINE_CAMERA_H
#define ENGINE_CAMERA_H
/* Prototypes of the functions defined in src/engine/camera/. */

#include "common.h"

struct FixedPosition3D;
struct CameraRotationTarget;
struct ViewSlot;
struct CameraInterpolationBody;

/* The camera slot whose data is body: the body starts right after the slot's callback word. */
static inline struct ViewSlot *camera_slot_of_body(struct CameraInterpolationBody *body)
{
    return (struct ViewSlot *)((void **)body - 1);
}

/* advance_three_component_interpolation.c */
void initialize_three_component_interpolation(void *state_data, s16 *target, s32 duration, s16 *current_values);

/* copy_camera_rotation.c */
void copy_camera_rotation(void);

/* lookup_byte_by_key.c */
u8 map_fullwidth_character_to_glyph_byte(s32 char_code);

/* move_view_record.c */
void move_view_record(struct ViewSlot *dst, struct ViewSlot *src);

/* queue_view_slot.c */
void queue_view_slot(int slot_selector);

/* restore_view_slot.c */
void restore_view_slot(s32 record_selector);

/* run_view_callbacks.c */
void run_view_callbacks(void);

/* run_view_slot_callback.c */
void run_view_slot_callback(struct ViewSlot *active, struct ViewSlot *queued, s32 slot_selector);

/* set_camera_targets.c */
void set_camera_targets(s16 *target_position, struct CameraRotationTarget *target_rotation, u16 transition_param);

/* set_camera_targets_packed.c */
void set_camera_targets_packed(struct FixedPosition3D *position, struct CameraRotationTarget *forwarded_ptr, u32 value, s32 forwarded_value);

/* state_defaults.c */
void reset_camera_transition_fields(void);

/* update_reset_button_hold.c */
int update_reset_button_hold(void);

/* Data declarations. */
extern s32 camera_default_origin_tail;
extern s32 camera_default_origin_xy;
extern s32 camera_default_rotation_tail;
extern s32 camera_default_rotation_xy;
extern short camera_shoulder_hold_ticks;
extern short camera_shoulder_repeat_latch;

#include "shared/vec3s.h"
void project_vector_by_view_angle(Vec3s *input, Vec3s *output);
#endif
