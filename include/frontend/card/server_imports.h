#ifndef FRONTEND_CARD_SERVER_IMPORTS_H
#define FRONTEND_CARD_SERVER_IMPORTS_H
/* The devkit memory-card server loads at 0x80400000. Its assertions name c_server.c. The TOWN window at 0x80405000
 * overlaps it and shares code at some addresses. MAIN contains the save callbacks at 0x80405A3C and 0x80405CB8.
 * This header declares named and numeric server calls, executable imports and library stubs. The names
 * func_804xxxxx give server addresses. Where a comment pairs an address with a readable name, both refer to the
 * same function. The named frame and slot helpers have their own addresses. Numeric calls can use the same layouts
 * as include/frontend/card.h. The server was linked against a development build of the executable. Its 0x8003xxxx
 * to 0x8007xxxx imports are declared once per address here. Those addresses fall inside functions or data in the
 * released SLUS. The prefix card_server_ marks a routine of that build or of the server itself; the word after the
 * prefix is the function that the corresponding calls of the release reach, and the comment beside the declaration
 * gives the address. Three names of the released game begin with the same words and are no imports:
 * card_server_initialized, card_server_filename and clear_card_server_initialized_flag. Unidentified imports use only
 * that build's address.
 * foreign-program: main 0x269000-0x275800; town 0x26E000-0x272000 */
#include "shared/gpu_packets.h"
#include "common.h"
#include "frontend/libcard/card_chooser.h"
struct CardDevDialogDisplay;
struct ColorCommand;
struct CardDevMenu10;
struct CardDevMenuEntry;
struct MenuDisplayNode;
struct ObjectPosition;
union MenuDisplayBlock;
union StorageVector;
struct CardBackgroundBody;
struct EllipseFanCommand;
struct ObjectNodeHeader;

struct CardChooserBody;
void release_devkit_node_handles(struct ObjectNodeHeader *node);
CardChooser *card_dev_create_or_reset_chooser(struct ObjectNodeHeader *request, s32 mode);

/* The first sets the glyph style of a list of glyphs up to its last one, the second that of one glyph. */
struct CardDevRowEntry;
void card_server_set_style_for_tagged_glyph_entries(struct CardDevRowEntry *entries, s32 mode); /* 0x80051DE4 */
void card_server_set_glyph_style_index(struct CardDevRowEntry *entry, s32 mode); /* 0x800514A8 */
/* The devkit executable's routine at the calls where the released game has noop_release_notification. */
void card_server_noop_release_notification(void *text); /* 0x80051FBC */

/* The controller words of that build's executable. They are volatile words of their own: every use loads its word
 * again by its own address, where the released game reads g_game_work.controller through one base address. */
extern volatile s32 boot_held_buttons;    /* 0x801379A8 */
extern volatile s32 boot_pressed_buttons; /* 0x801379B0 */

/* server functions at their true addresses */
s32 card_server_card_dev_event_ioe_handler(void); /* 0x804009C0 */
s32 card_server_card_dev_event_error_handler(void); /* 0x804009D4 */
s32 card_server_card_dev_event_timeout_handler(void); /* 0x804009E8 */
s32 card_server_card_dev_event_new_handler(void); /* 0x804009FC */
struct CardDevCommandPanel;
void card_dev_release_command_panel_text(struct CardDevCommandPanel *panel);
struct CardDevDialogDisplay;
void card_dev_initialize_command_panel(struct CardDevCommandPanel *panel, struct ObjectNodeHeader *owner);
void init_menu_primitive_settings_b(void *templates, void *primary, void *secondary); /* 0x80404708 */
void card_dev_set_slot_index_and_owner(struct CardDevMenu10 *record, struct ObjectNodeHeader *owner, s32 slot_index);   /* the server copy of card_boot_set_slot_index_and_owner */

/* Imported declarations, one per address. */
void card_server_format_fullwidth_decimal(s32, void *); /* 0x8003830C */
void *card_server_allocate_flagged_object_node(s32 mode); /* 0x8003C480 */
void *card_server_initialize_scene_object_in_buffer(s32, void *, s32); /* 0x8003C714 */
void card_server_request_scene_dispatch_state(s32 state); /* 0x8003D548 */
void card_server_card_diagnostic_printf(const char *format, ...); /* 0x8003FA78, the name is not certain */
void card_server_create_deferred_resource_transition_task(s32, s32, s32, s32); /* 0x8003FD58 */
/* 0x80040560 */
void card_server_register_node(void *node, s16 (*draw_callback)(void *body, struct ObjectPosition *position,
                                                                struct MenuDisplayNode *node));
/* Drawing order of the 21 parts of the information panel. card_info_bind_template passes it to
 * card_server_build_reverse_indexed_chain, which links the parts and returns the head of the chain. */
extern u8 card_info_panel_draw_order[21];
/* 0x80047358 */
struct MenuDisplayNode *card_server_build_reverse_indexed_chain(void *entries, void *template_data, s32 entry_count);
struct SpriteFrameState;
s32 func_80047938(void *, struct ObjectPosition *, struct SpriteFrameState *);
s32 card_server_find_active_list_node(void *); /* 0x80047FD8 */
s32 func_800484A4(s32, s32 *);
/* 0x8004DBDC */
s16 card_server_draw_tinted_node_sprites_scratch(void *body, struct ObjectPosition *position,
                                                 struct MenuDisplayNode *node);
struct CardDevMenu4;
struct CardDevSaveDestinationNode;
/* Its result is stored in the SME frame entry's next link, like the card_server_build_reverse_indexed_chain callers' results. */
struct MenuDisplayNode *card_dev_bind_info_template(struct CardDevMenuEntry **entries);
struct CardDevSlotMenu;
void card_dev_init_slot_pair_panel(struct CardDevSlotMenu *panel, struct ObjectNodeHeader *owner);
struct FrameState;
s32 card_server_advance_timed_tagged_stream(struct FrameState *cursor); /* 0x8004DCCC */
struct FrameNode;
/* 0x8004DDBC */
void card_server_initialize_scaled_entry_cursor(struct FrameState *cursor, struct FrameNode *entry, void **output);
void *card_server_build_positioned_text_glyphs(u8 *, const u8 *, s32); /* 0x80051520 */
void card_server_format_int_space_padded(s32, s32, u8 *); /* 0x80051804 */
void card_server_format_int_zero_padded(s32, s32, void *); /* 0x8005184C */
void card_server_uint_to_dec_str(u32, void *); /* 0x80051898 */
void card_server_convert_string_digits_to_small_glyphs(u8 *); /* 0x80051900 */
void *card_server_decode_fullwidth_text(void *, const void *, s32); /* 0x80051B50 */
s32 card_server_advance_index_with_directional_clamp(s32 index, s32 step, u8 limit); /* 0x80056450 */
void *card_server_get_menu_count_template(s32); /* 0x80056F14 */
s32 card_server_advance_index_with_single_wrap(s32 index, s32 delta, s32 limit); /* 0x80058FF0 */
void card_server_SD_Call(s32 command); /* 0x80063FF8 */
s32 card_server_VSync(s32 mode); /* 0x800702F0 */
u16 card_server_GetTPage(s32 depth, s32 blend, s32 x, s32 y); /* 0x80078570 */
u16 card_server_GetClut(s32 x, s32 y); /* 0x80078640 */
/* Devkit libc stubs. The string builders still share byte and word buffer views. */
void card_server_exit(s32 status) __attribute__((noreturn)); /* 0x8007BEF0 */
void card_server_puts(const char *message); /* 0x8007BF18 */
void card_server_strcat(char *, const void *); /* 0x8007BF50 */
void card_server_strcpy(char *, const char *); /* 0x8007BF80 */
void card_server_bzero(void *buffer, s32 size); /* 0x8007BFE0 */
s32 card_server_printf(const char *format, ...); /* 0x8007C040 */
/* Devkit BIOS backup initialization and event stubs. */
void card_server__bu_init(void); /* 0x8007C958 */
s32 card_server_OpenEvent(u32 event_class, s32 spec, s32 mode, s32 (*callback)(void)); /* 0x8007C998 */
s32 card_server_CloseEvent(s32 event); /* 0x8007C9A8 */
s32 card_server_TestEvent(s32 event); /* 0x8007C9C8 */
s32 card_server_EnableEvent(s32 event); /* 0x8007C9D8 */
s32 card_server_EnterCriticalSection(void); /* 0x8007CA38 */
void card_server_ExitCriticalSection(void); /* 0x8007CA48 */
/* Devkit file stubs, at a common +0x129B4 offset from the resident SDK stubs. */
s32 card_server_open(const char *path, s32 flags); /* 0x8007CA58 */
s32 card_server_lseek(s32 file, s32 offset, s32 origin); /* 0x8007CA68 */
s32 card_server_read(s32 file, void *buffer, s32 size); /* 0x8007CA78 */
s32 card_server_write(s32 file, void *buffer, s32 size); /* 0x8007CA88 */
void card_server_close(s32 file); /* 0x8007CA98 */
void card_server_format(const char *device); /* 0x8007CAA8 */
struct MainCardDirectoryEntry;
s32 card_server_firstfile2(const char *pattern, struct MainCardDirectoryEntry *entry); /* 0x8007CAB8 */
struct MainCardDirectoryEntry *card_server_nextfile(struct MainCardDirectoryEntry *entry); /* 0x8007CAC8 */
void card_server_rename(const char *old_path, const char *new_path); /* 0x8007CAD8 */
void card_server_erase(const char *path); /* 0x8007CAE8 */
void card_server_ChangeClearPAD(s32 mode); /* 0x8007CB08 */
/* The server's own copy of libcard. The plain names are the stubs of the main executable. */
s32 card_server__card_status(s32); /* 0x80408644 */
void card_server__card_wait(s32); /* 0x80408654 */
s32 card_server__card_info(s32); /* 0x80408664 */
s32 card_server__card_load(s32); /* 0x80408674 */
s32 card_server__card_clear(s32 channel); /* 0x80408684 */
void card_server_InitCARD(s32 enable_pad); /* 0x804086DC */
void card_server_StartCARD(void); /* 0x80408730 */
/* --- end of imports --- */

/* The two frame draw contexts of the card server, 0x108D4 bytes apart as upper_draw_context is. */
extern GpuContext card_dev_draw_context[2];

#endif
