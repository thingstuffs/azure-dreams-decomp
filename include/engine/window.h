#ifndef ENGINE_WINDOW_H
#define ENGINE_WINDOW_H
/* Prototypes of the functions defined in src/engine/window/. */

#include "common.h"
#include "engine/window/cursor_body.h"
#include "engine/window/model.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct MessageWindowImage;
struct AttachedMessageWindowBody;
struct ObjectPosition;
struct SpriteFrameState;
struct MenuChoiceCursorStorage;
struct AnimatedMenuPanelBody;
struct AnimatedMenuPanelNode;
struct ScriptController;
struct WindowOverlayBody;

/* advance_cursor_extent.c */
void rotate_window_overlay_out(struct WindowOverlayBody *overlay);

/* cleanup_window_object.c */
void cleanup_window_object(WindowObjectBody *window);

/* confirm_list_menu_choice.c */
void confirm_list_menu_choice(struct WindowOverlayBody *overlay, ObjectPosition *position, SpriteFrameState *sprite);

/* confirm_menu_choice.c */
void confirm_menu_choice(struct WindowOverlayBody *overlay, ObjectPosition *position, SpriteFrameState *sprite);

/* confirm_timed_menu_choice.c */
void confirm_timed_menu_choice(struct WindowOverlayBody *overlay);

/* create_blinking_cursor_object.c */
void create_blinking_cursor_object(struct ObjectNodeHeader *node_addr, WindowModel *model, struct WindowOverlayBody *overlay, s16 child_index, s32 variant_offset, struct ScriptController *owner);

/* create_cursor_object.c */
void create_cursor_object(struct ObjectNodeHeader *task_buffer, WindowModel *model, struct WindowOverlayBody *window, s16 child_index, struct ScriptController *owner);


/* create_runtime_task.c */
void initialize_message_window_runtime_task(void);

/* create_window_object.c */
void create_window_object(struct ObjectNodeHeader *object_addr, WindowModel *model, struct ScriptController *controller);

/* create_window_overlay_object.c */
void create_window_overlay_object(struct ObjectNodeHeader *node_addr, WindowModel *display, struct MessageWindowImage *image, WindowObjectBody *parent, s32 child_index, struct ScriptController *owner);

/* draw_window_rects.c */
void draw_window_rects(DRAW_DESC *desc);

/* entry_copy_window_offset_rectangle.c */
void select_menu_initializer_from_message_handler(struct WindowOverlayBody *overlay);

/* entry_runtime_reset_state_on_trigger_bits.c */
void create_window_cursor_and_install_reset(struct WindowOverlayBody *overlay);

/* entry_sd_call.c */
void handle_wrapping_menu_cursor_input(struct WindowOverlayBody *window, ObjectPosition *position, SpriteFrameState *sprite);

/* grow_window_extent.c */
void display_speaker_name_plate(struct AttachedMessageWindowBody *window);

/* init_cursor_color_object.c */
void init_cursor_color_object(struct MenuChoiceCursorStorage *object, WindowModel *model, struct WindowOverlayBody *overlay, s16 index, s16 variant_offset, struct ScriptController *owner);

#include "engine/window/cursor_init.h"

/* init_menu_choice_object.c */
void init_menu_choice_object(struct WindowOverlayBody *overlay);

/* init_menu_choice_timed.c */
void init_menu_choice_timed(struct WindowOverlayBody *overlay);

/* init_menu_choice_wide.c */
void init_menu_choice_wide(struct WindowOverlayBody *overlay);

/* init_menu_panel.c */
void init_menu_panel(struct AnimatedMenuPanelBody *panel, s32 style_flags, const char *label_text, s16 x, s16 y, s32 size);

/* init_window_object.c */
void init_window_object(WindowObjectBody *window);

/* invoke_window_object_callback.c */
void invoke_window_object_callback(WindowObjectBody *window, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* mark_menu_slot_used.c */
void signal_window_close_to_parent(struct WindowOverlayBody *overlay);

/* mark_state_when_flag_50_set.c */
void advance_message_after_cursor_removal(struct WindowOverlayBody *overlay);

/* mark_state_when_flag_51_set.c */
void request_message_advance_on_second_flag(struct WindowOverlayBody *overlay);

/* queue_unwindowed_texture_draw_mode.c */
void queue_unwindowed_texture_draw_mode(s32 ot_index);

/* advance_window_close_counter.c */
void rotate_window_out_and_cleanup(WindowObjectBody *window);

/* runtime_assign_code_callback.c */
void wait_both_window_flags(WindowObjectBody *window);

/* runtime_decrease_state_by_a.c */
void finish_rotating_window_in(WindowObjectBody *window);

/* wait_menu_confirm_countdown.c */
void wait_menu_confirm_countdown(struct WindowOverlayBody *overlay);

/* await_window_signal.c */
void await_window_signal(WindowObjectBody *window);

/* reset_state_on_button_press.c */
void dismiss_advance_cursor_on_button_press(struct WindowOverlayBody *overlay);

/* scale_random_by_limit.c */
u32 scale_random_by_limit(u16 limit);

/* scroll_window_x.c */
void rotate_window_in_and_create_overlay(WindowObjectBody *window);

/* scroll_window_y.c */
void rotate_overlay_y_toward_zero(struct WindowOverlayBody *overlay);

/* set_user_name_win.c */
void set_user_name_win(s32 window_value);

/* install_speaker_name_plate_handler.c */
void install_speaker_name_plate_handler(struct AttachedMessageWindowBody *window);

/* shrink_window_and_signal_linked_record.c */
void dispatch_window_fade_and_update_extents(struct AttachedMessageWindowBody *window, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* shrink_window_extent.c */
void fade_and_shrink_window_on_value_change(struct AttachedMessageWindowBody *window);

void update_blinking_cursor_with_dark_idle(WindowCursorBody *cursor, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* unlink_cursor_when_finished.c */
s32 unlink_window_part_when_asked(WindowNodeHead *window);

/* update_cursor_blink_colors.c */
void update_cursor_blink_colors(WindowCursorBody *cursor, ObjectPosition *position, SpriteFrameState *sprite);

/* update_cursor_callback.c */
void update_cursor_callback(WindowCursorBody *cursor, ObjectPosition *position, SpriteFrameState *sprite);

/* update_menu_choice_timed.c */
void update_menu_choice_timed(struct WindowOverlayBody *overlay);

/* update_window_extents.c */
void update_window_extents(DRAW_DESC *draw, s32 offset);

/* update_window_state.c */
void update_window_overlay(struct WindowOverlayBody *overlay, ObjectPosition *position, SpriteFrameState *sprite, s32 child_state);

/* create_animated_menu_panel.c */
struct AnimatedMenuPanelNode *create_animated_menu_panel(s32 style_flags, s16 start_x, s16 start_y, s16 target_x, s16 target_y, s16 width, s32 flags, const char *label_text);

/* window_wait_then_play_sound.c */
void activate_delayed_window_resource(struct AttachedMessageWindowBody *window);

/* Data declarations. */
extern struct ObjectNodeHeader *current_window_object;


#endif
