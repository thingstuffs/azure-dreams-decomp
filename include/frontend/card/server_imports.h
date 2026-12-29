#ifndef FRONTEND_CARD_SERVER_IMPORTS_H
#define FRONTEND_CARD_SERVER_IMPORTS_H
/* The devkit memory-card server loads at 0x80400000. Its assertions name c_server.c. The TOWN window at 0x80405000
 * overlaps it and shares code at some addresses. MAIN contains the save callbacks at 0x80405A3C and 0x80405CB8.
 * This header declares named and numeric server calls, executable imports and library stubs. The 0x804xxxxx names
 * give server addresses. Where a comment pairs an address with a readable name, both refer to the same function.
 * The named frame and slot helpers have their own addresses. Numeric calls can use the same layouts as
 * include/frontend/card.h. For example, func_80402974 takes the same node, block and vector pointers as
 * card_dev_init_view_defaults. The server linked against a development build of the executable. Its 0x8003xxxx to
 * 0x8007xxxx imports are declared once per address here. Those addresses fall inside functions or data in the
 * released SLUS. In printf_8007C040, printf names the function reached by the corresponding calls in the release
 * and 8007C040 gives its development build address. Unidentified imports use only that build's address.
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
void set_card_chooser_request_and_mode(struct CardChooserBody *menu, struct ObjectNodeHeader *request, s32 mode);
CardChooser *create_card_dev_chooser(struct ObjectNodeHeader *request, s32 mode);

/* The first sets the glyph style of a list of glyphs up to its last one, the second that of one glyph. */
struct CardDevRowEntry;
void set_style_for_tagged_glyph_entries_80051DE4(struct CardDevRowEntry *entries, s32 mode);
void set_glyph_style_index_800514A8(struct CardDevRowEntry *entry, s32 mode);
/* devkit executable: release one glyph list (the card UI's own build calls noop_release_notification here) */
void func_80051FBC(void *text);

/* server functions at their true addresses */
s32 card_dev_event_ioe_handler_804009C0(void);
s32 card_dev_event_error_handler_804009D4(void);
s32 card_dev_event_timeout_handler_804009E8(void);
s32 card_dev_event_new_handler_804009FC(void);
struct CardDevCommandPanel;
void card_dev_release_command_panel_text(struct CardDevCommandPanel *panel);
struct CardDevDialogDisplay;
void card_dev_initialize_command_panel(struct CardDevCommandPanel *panel, struct ObjectNodeHeader *owner);
void func_80404708(void *templates, void *primary, void *secondary);
void func_80402974(struct MenuDisplayNode *templates, union MenuDisplayBlock *primary, union StorageVector *secondary);   /* card_dev_init_view_defaults */
void func_80403DA0(struct CardDevMenuEntry *entry, union MenuDisplayBlock *placement, s32 *settings, s32 slot_index);   /* card_dev_init_row_view */
void func_80404254(struct CardDevMenu10 *record, s32 entry_count);
void card_dev_set_slot_index_and_owner(struct CardDevMenu10 *record, struct ObjectNodeHeader *owner, s32 slot_index);   /* the server copy of card_boot_set_slot_index_and_owner */

/* Imported declarations, one per address. */
void func_8003830C(s32, void *);
void *allocate_card_object_8003C480(s32 mode);
void *initialize_scene_object_in_buffer_8003C714(s32, void *, s32);
void request_scene_dispatch_state_8003D548(s32 state);
void card_diagnostic_printf_8003FA78(const char *format, ...);
void begin_card_chooser_exit_transition_8003FD58(s32, s32, s32, s32);
void func_80040560(void *, void *);
/* Drawing order of the 21 parts of the information panel. card_info_bind_template passes it to
 * build_reverse_indexed_chain_80047358, which links the parts and returns the head of the chain. */
extern u8 card_info_panel_draw_order[21];
struct MenuDisplayNode *build_reverse_indexed_chain_80047358(void *entries, void *template_data, s32 entry_count);
struct SpriteFrameState;
s32 func_80047938(void *, struct ObjectPosition *, struct SpriteFrameState *);
s32 find_active_list_node_80047FD8(void *);
s32 func_800484A4(s32, s32 *);
s16 draw_tinted_node_sprites_scratch_8004DBDC(void *body, struct ObjectPosition *position, struct MenuDisplayNode *node);
struct CardDevMenu4;
struct CardDevSaveDestinationNode;
/* Its result is stored in the SME frame entry's next link, like the build_reverse_indexed_chain_80047358 linkers' results. */
struct MenuDisplayNode *card_dev_bind_info_template(struct CardDevMenuEntry **entries);
struct CardDevSlotMenu;
void func_80407688(struct CardDevSlotMenu *panel, struct ObjectNodeHeader *owner);
struct FrameState;
s32 advance_timed_tagged_stream_8004DCCC(struct FrameState *cursor);
struct FrameNode;
void initialize_scaled_entry_cursor_8004DDBC(struct FrameState *cursor, struct FrameNode *entry, void **output);
void *build_positioned_text_glyphs_80051520(u8 *, const u8 *, s32);
void func_80051804(s32, s32, u8 *);
void format_int_zero_padded_8005184C(s32, s32, void *);
void func_80051898(u32, void *);
void convert_string_digits_to_small_glyphs_80051900(u8 *);
void *func_80051B50(void *, const void *, s32);
s32 advance_index_with_directional_clamp_80056450(s32 index, s32 step, u8 limit);
void *func_80056F14(s32);
s32 advance_index_with_single_wrap_80058FF0(s32 index, s32 delta, s32 limit);
void SD_Call_80063FF8(s32 command);
s32 VSync_800702F0(s32 mode);
u16 GetTPage_80078570(s32 depth, s32 blend, s32 x, s32 y);
u16 GetClut_80078640(s32 x, s32 y);
/* Devkit libc stubs. The string builders still share byte and word buffer views. */
void exit_8007BEF0(s32 status) __attribute__((noreturn));
void puts_8007BF18(const char *message);
void strcat_8007BF50(char *, const void *);
void strcpy_8007BF80(char *, const char *);
void bzero_8007BFE0(void *buffer, s32 size);
s32 printf_8007C040(const char *format, ...);
/* Devkit BIOS backup initialization and event stubs. */
void _bu_init_8007C958(void);
s32 OpenEvent_8007C998(u32 event_class, s32 spec, s32 mode, s32 (*callback)(void));
s32 CloseEvent_8007C9A8(s32 event);
s32 TestEvent_8007C9C8(s32 event);
s32 EnableEvent_8007C9D8(s32 event);
s32 EnterCriticalSection_8007CA38(void);
void ExitCriticalSection_8007CA48(void);
/* Devkit file stubs, at a common +0x129B4 offset from the resident SDK stubs. */
s32 open_8007CA58(const char *path, s32 flags);
s32 lseek_8007CA68(s32 file, s32 offset, s32 origin);
s32 read_8007CA78(s32 file, void *buffer, s32 size);
s32 write_8007CA88(s32 file, void *buffer, s32 size);
void close_8007CA98(s32 file);
void format_8007CAA8(const char *device);
struct MainCardDirectoryEntry;
s32 firstfile2_8007CAB8(const char *pattern, struct MainCardDirectoryEntry *entry);
struct MainCardDirectoryEntry *nextfile_8007CAC8(struct MainCardDirectoryEntry *entry);
void rename_8007CAD8(const char *old_path, const char *new_path);
void erase_8007CAE8(const char *path);
void ChangeClearPAD_8007CB08(s32 mode);
/* The server's own copy of libcard. Its names carry the address because the plain names are the stubs of the main executable. */
s32 _card_status_80408644(s32);
void _card_wait_80408654(s32);
s32 _card_info_80408664(s32);
s32 _card_load_80408674(s32);
s32 _card_clear_80408684(s32 channel);
void InitCARD_804086DC(s32 enable_pad);
void StartCARD_80408730(void);
/* --- end of imports --- */

/* The two frame draw contexts of the card server, 0x108D4 bytes apart as upper_draw_context is. */
extern GpuContext card_dev_draw_context[2];

#endif
