#include "engine/graphics/sprite_packet.h"
#include "engine/audio/sequence_control.h"
#include "engine/effect/cd_sequence.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/graphics/sprite_list.h"
#include "sdk/libetc.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "sdk/libapi.h"
/* Resident helpers for rendering, resource loading, text, menu state and sound command dispatch. */
#include "script_symbols.h"
#include "slus/resource_transition_task.h"
#include "slus/menu_count_template.h"
#include "slus/list_cursor_e0.h"
#include "shared/object_node.h"
#include "shared/sound_state.h"
#include "common.h"
#include "engine/audio/commands.h"
#include "slus/utility_hooks.h"
#include "shared/sound_volume.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "slus/jtbl_800517CC.h"
#include "slus/jtbl_80052144.h"
#include "shared/timed_stream.h"
#include "engine/entity.h"
#include "engine/graphics.h"
#include "engine/text.h"
#include "slus.h"
#include "engine/audio.h"
#include "engine/audio/data.h"
#include "engine/menu.h"
#include "dungeon/menu_cache.h"
#include "engine/resource.h"
#include "engine/scene.h"
#include "engine/sprite.h"
#include "engine/audio/spu.h"
#include "engine/item.h"
#include "engine/object.h"
#include "engine/texture.h"
#include "sdk/libc.h"
#include "engine/cd.h"
#include "engine/audio/slots.h"
#include "engine/effect.h"
#include "sdk/libspu.h"
#include "slus/data.h"
#include "shared/dungeon_item_entries.h"
#include "slus/display_commands.h"
#include "engine/node.h"
#include "shared/object_node_flags.h"
#include "slus/cue_parameters_data.h"
#include "engine/texture/sprite_resource_buffers_data.h"
#include "slus/animation_tick_data.h"
#include "engine/audio/spu/sound_register_helpers.h"
#include "engine/cd_commands.h"

/* Initialize memory card services and disable automatic pad interrupt clearing. */
void initialize_memory_card_services(s32 enable_pad) {
    InitCARD(enable_pad);
    StartCARD();
    _bu_init();
    ChangeClearPAD(0);
}

/* Clear count words starting at dst. */
void zero_words(void *dst, s32 count) {
    s32 *word = dst;

    while (count != 0) {
        *word = 0;
        count--;
        word++;
    }
}

/* Copy count words from src to dst. */
void copy_words_forward(void *dst, const void *src, int count) {
    s32 *to = dst;
    const s32 *from = src;

    while (count != 0) {
        *to = *from;
        from++;
        count--;
        to++;
    }
}

struct Elem {
    unsigned char b0;
    unsigned char pad1;
    unsigned char pad2;
    unsigned char pad3;
    int f4;
};

struct Dst {
    struct Elem *f0;
    unsigned char f4;
    unsigned char f5;
    unsigned char pad6;
    unsigned char pad7;
    int f8;
    int fc;
    int f10;
    unsigned short f14;
};

/* Select an entry and reset the state's entry flags and value. */
void select_record_entry_and_value(void *state_data, void *entry_data, short index) {
    struct Dst *state = state_data;
    struct Elem *entries = entry_data;
    state->f0 = entries + index;
    state->f4 = index;
    state->f5 = entries->b0;
    state->f14 &= 0x9FFF;
    state->f8 = state->f0->f4;
}

/* Swap two words. */
void swap_int_values(int *left, int *right)
{
    int saved = *left;
    *left = *right;
    *right = saved;
}

/* Set the pointed-to flag. */
void set_byte_one(unsigned char *flag)
{
    *flag = 1;
}

/* Return the supplied value. */
int identity_int(int value)
{
    return value;
}

/* Return the global status block. */
int *read_sound_stream_cue_pointer(void) {
    return cd_cue_parameters;
}

/* Return the sound payload to send next. */
void *read_sound_payload_slot(void)
{
    return sound_payload_buffer;
}

/* Set the sound payload to send next. */
void set_sound_payload_slot(void *payload)
{
    sound_payload_buffer = payload;
}

/* Wait for 512 vertical synchronization intervals. */
void wait_512_vertical_syncs(void) {
    int frames_left;
    for (frames_left = 0x200; frames_left > 0; frames_left--) {
        VSync(0);
    }
}

/* Pack a tag and 23-bit ID into a record and store its accompanying value. */
void pack_tagged_resource_descriptor(int tag, int id, int *descriptor, int value)
{
    id &= 0x7FFFFF;
    tag <<= 23;
    id |= tag;
    descriptor[0] = id;
    descriptor[1] = value;
}

extern void *free_node_list_head;

/* Push a node onto the free list and clear its second word. */
void push_node_onto_free_list(ObjectNodeHeader *node)
{
    void *old_head;
    old_head = free_node_list_head;
    free_node_list_head = node;
    node->pprev = 0;
    node->next = old_head;
}

extern ObjectNodeHeader *active_node_list_head;

/* Set flag bits 0xC00 on every node in the global list. */
void flag_all_active_nodes(void)
{
    ObjectNodeHeader *node = active_node_list_head;

    if (node != 0) {
        do {
            node->flags |= NODE_SKIP_CALLBACK | NODE_SKIP_DRAW;
            node = node->next;
        } while (node != 0);
    }
}

/* Count entries in a NULL-terminated pointer array. */
int count_null_terminated_pointers(void **entries)
{
    int count;

    count = 0;
    if (entries[0] != 0) {
        do {
            entries++;
            count++;
        } while (*entries != 0);
    }
    return count;
}

/* Append a value to the global word list and restore its zero terminator. */
void append_terminated_runtime_word(void (*value)(void))
{
    *runtime_callback_write_cursor = value;
    runtime_callback_write_cursor++;
    *runtime_callback_write_cursor = 0;
}

/* Return the stride index relative to base, or -1 when it reaches the limit. */
short get_bounded_stride_index(unsigned int value, unsigned int base, unsigned short stride, unsigned short limit)
{
    unsigned int index = (value - base) / stride;
    if (index >= limit) {
        return -1;
    }
    return index;
}


/* Configure an entity with a signed halfword value and update its status. */
void apply_actor_template_and_class(ActorRecord *entity, int species, DungeonItemEntry *item)
{
    apply_actor_template_and_direction(entity, species, item);
    update_owner_class_bits(entity);
}

/* Return zero for any argument list. */
s32 return_zero_variadic(const char *format, ...)
{
    return 0;
}


/* Forward four values and trigger status event 0x300. */
void set_cd_cue_and_submit_sound_command(int first, int second, int third, int fourth)
{
    sound_set_cd_cue_parameters(first, second, third, fourth);
    SD_Call(0x300);
}

/* Combine the status block's low 24-bit tick value with its base adjustment. */
int read_stream_cue_start_offset(void)
{
    int *status = read_sound_stream_cue_pointer();
    int ticks = status[2] & 0xFFFFFF;
    ticks -= 0x20;
    return ticks + status[1];
}

/* Draw each linked mesh from its node position and signed depth bias. */
int draw_linked_lit_meshes(void *object, ObjectPosition *position, SpriteFrameState *sprite)
{
    void *current = object;
    ObjectNodeHeader *next_node;

    do {
        draw_lit_mesh(current, position, sprite, sprite->depth_bias);
        next_node = NODE_HEADER(current)->chain_next;
        current = NODE_BODY(next_node);
        if (next_node == 0)
            break;
        position = next_node->position;
        sprite = next_node->sprite;
    } while (1);

    return 0;
}

struct ObjectPosition;
struct SpriteFrameState;

/* Return the query result as a signed halfword. */
short draw_linked_sprites_and_narrow_result(void *payload, struct ObjectPosition *coords, struct SpriteFrameState *sprite)
{
    return draw_linked_sprites(payload, coords, sprite);
}

/* Run both update steps on an entity. */
void advance_sprite_animation_and_textures(void *entity)
{
    advance_actor_step_sequence((SpriteFrameState *)entity);
    upload_entry_textures(entity);
}

/* Clear all six resident sprite resource slots. */
void clear_sprite_work_table(void)
{
    bzero(sprite_resource_slots, sizeof sprite_resource_slots);
}

/* Return the indexed 0xD000-byte global block. */
void *get_sprite_resource_slot_buffer(s32 index)
{
    return &sprite_resource_slot_buffers[index];
}

/* The palette follows the four 0x2000-byte blocks of an image. */
u16 *get_image_palette_address(u16 *image)
{
    return image + 0x4000;
}

/* Compute a block index from a raw address using signed division by 0xD000. */
s32 get_resource_block_index_from_address(struct SpriteBundle *address)
{
    return ((s32)address - (s32)sprite_resource_slot_buffers) / 0xD000;
}


/* Set entity flag 0x400 and reselect its entry. */
void select_sprite_entry_with_flag(SpriteFrameState *sprite, short index, short offset) {
    sprite->flags |= SPRITE_DOUBLE_OFFSETS;
    select_sprite_entry(sprite, index, offset);
}

/* Load the indexed entry from table zero. */
void load_default_object_palette(short index)
{
    load_resource_and_mirror_palette(index, 0);
}

/* Load the indexed entry from table one and return the result. */
int load_wand_palette(short index)
{
    return load_resource_and_mirror_palette(index, 1);
}

/* Load the indexed entry from table two. */
void load_equipment_change_palette(short index)
{
    load_resource_and_mirror_palette(index, 2);
}

/* Return the result of query zero. */
SpriteBundle **load_dungeon_sprite_bundle(void)
{
    return load_indexed_sprite_bundle(0);
}

/* Return the result of query one. */
SpriteBundle **load_town_sprite_bundle(void)
{
    return load_indexed_sprite_bundle(1);
}

/* Return the result of query two. */
SpriteBundle **load_alternate_town_sprite_bundle(void)
{
    return load_indexed_sprite_bundle(2);
}

/* Return the indexed global table value. */
void *read_display_spacing_word(int index)
{
    return display_spacing_word_table[index];
}

/* Read the indexed byte from the global table. */
s32 read_display_spacing_byte(s32 index) {
    return display_spacing_byte_table[index];
}

/* Count nonzero entries up to the supplied limit. */
s32 count_nonzero_word_prefix(u16 **entries, s32 limit)
{
    s32 count = 0;

    if (limit > 0) {
        do {
            if (*entries == 0) {
                break;
            }
            count++;
            entries++;
        } while (count < limit);
    }
    return count;
}

/* Append a node to the end of a linked list. */
void append_linked_chain(ItemMenuPart *tail, ItemMenuPart *node) {
    while (tail->next != 0) {
        tail = tail->next;
    }
    tail->next = node;
}

/* Test whether the type equals 0x14. */
int is_type_twenty(int type)
{
    return type == 0x14;
}

/* Test whether the record's low five type bits equal 0x14. */
int record_has_type_twenty(DungeonItemEntry *item)
{
    return is_type_twenty(item->flags & 0x1F);
}

/* Process an object using the fixed global table. */
void get_item_name(struct DungeonItemEntry *item) {
    get_item_name_text(item, item_name_text_table);
}

struct DungeonItemEntry;

/* Return flag bit 0x400 from the status query. */
int read_item_category_flag_ten(struct DungeonItemEntry *item) {
    return get_item_category_flags(item) & 0x400;
}

/* Map the first set low flag bit to priority 0, 1, or 2, defaulting to 3. */
int get_low_flag_priority(int flags) {
    int priority = 3;

    if (flags & 1) {
        priority = 0;
    } else if (flags & 2) {
        priority = 1;
    } else if (flags & 4) {
        priority = 2;
    }

    return priority;
}

/* Return the record's flag priority, or 3 when its enabling byte is clear. */
s32 get_enabled_record_flag_priority(ActorRecord *actor)
{
    int priority = 3;

    if (actor->species != 0) {
        priority = get_low_flag_priority(actor->flags14);
    }

    return priority;
}

/* Set the pointed-to flag and return one. */
int set_flag_and_return_success(int *flag)
{
    *flag = 1;
    return 1;
}

/* Build the pair of line packets that outline the rectangle. */
void initialize_packet_pair_from_record(ColorCommand *line, const RECT *rect)
{
    init_paired_packet_records(line, rect);
}

/* Advance an index by delta and correct a single wrap in either direction. */
int advance_index_with_single_wrap(int index, int delta, int limit) {
    index += delta;
    if (delta > 0) {
        if (index < limit) {
        } else {
            index -= limit;
        }
    } else {
        index = (index >= 0) ? index : (limit + index);
    }
    return index;
}

/* Return the display template for a menu row count from the global table. */
void *get_menu_count_template(int count)
{
    return menu_count_template_table[count];
}

/* The coin category takes its price from the item supplied by the value dispatcher. */
int read_second_argument_scaled_byte(s32 unused_value, struct DungeonItemEntry *item) {
    return get_scaled_byte_value(item);
}

/* file_load_com: process the item with mode one. */
s32 get_item_sell_money(struct DungeonItemEntry *item)
{
    return calc_item_value(item, 1);
}

/* Computes the item purchase value with mode zero. */
s32 get_item_buy_money(struct DungeonItemEntry *item)
{
    return calc_item_value(item, 0);
}

/* Clear the 0x50-byte table at address 0x80013564. */
void clear_floor_resource_state_table(void) {
    bzero(GAME_STATE->item_data_keys, 0x50);
}

/* Compare two signed words by subtraction. */
int compare_int_values(int *left, int *right)
{
    return *left - *right;
}

/* Count entries in a NULL-terminated pointer array. */
s32 count_pointer_list_entries(DungeonItemEntry **entries)
{
    DungeonItemEntry **list;
    s32 count;

    list = entries;
    count = 0;
    if (*list != 0) {
        do {
            list++;
            count++;
        } while (*list != 0);
    }
    return count;
}

/* Compare strings by their first characters' translated ordering values. */
int compare_mapped_leading_bytes(unsigned char **left, unsigned char **right)
{
    unsigned char *left_text = *left;
    unsigned char *right_text = *right;

    return current_sort_rank_table[*left_text] - current_sort_rank_table[*right_text];
}

/* Sort the supplied elements using their comparator. */
void sort_with_comparator(void *base, s32 count, s32 size, s32 (*compar)(u8 *, u8 *))
{
    selection_sort_elements(base, count, size, compar);
}

/* Creates a node that watches no value; the last word is passed on unused. */
void create_single_callback_payload(unsigned long unused_value) {
    create_node_with_record_pair(0, 1, unused_value);
}

/* Find the target node in the global linked list. */
ObjectNodeHeader *find_active_list_node(ObjectNodeHeader *target)
{
    ObjectNodeHeader *node = active_node_list_head;

    while (node != 0) {
        if (node == target) {
            break;
        }
        node = node->next;
    }

    return node;
}

/* Count the display commands of a list through the first one whose flags have bit 0x80 set (the end of the list). */
int count_tagged_records(SpritePartTexture *commands) {
    int count = 0;

    /* BYTES: The end mark is read as an unsigned byte here; a signed test changes the load. */
    do {
        count++;
    } while (((u8)commands++->flags & 0x80) == 0);

    return count;
}

/* Process the fixed global record with command six. */
void submit_global_cd_command_six(void)
{
    Control_CD(CdlReadN, &global_cd_command_six_payload, 0);
}

/* Submits CD command six using the global command state. */
void load_bin_nametwin(void)
{
    submit_global_cd_command_six();
}

/* Opens the item view of entry zero with the given text; returns the view. */
void *create_item_view_without_event(struct ObjectNodeHeader *owner, char *item_text)
{
    return create_item_view_for_entry(owner, item_text, 0);
}

/* Start a timed stream at node: scale its duration by the animation tick rate and, when there is an
 * output word, write the node's value to it. */
void initialize_scaled_entry_cursor(FrameState *stream, FrameNode *node, void **cursor) {
    stream->node = node;
    stream->countdown = node->duration / animation_tick_scale;
    stream->output = cursor;
    if (cursor != 0) {
        *cursor = node->value;
    }
}

/* Step over one display command: a shaded command (0x30) is followed by its colour slot. */
DisplayCommand *advance_packed_record_by_type(DisplayCommand *command) {
    u8 type = command->code & 0xF0;

    switch (type) {
    case 0x30:
        command += 2;
        break;
    case 0x20:
    default:
        command += 1;
        break;
    }
    return command;
}

/* Encode the value's nibbles and fixed dimensions into a four-byte record. */
void glyph_id_to_rect(u32 glyph_id, u8 *rect) {
    rect[0] = (glyph_id & 0xF) << 3;
    rect[1] = (glyph_id & 0xF0) - 0x20;
    rect[2] = 8;
    rect[3] = 0x10;
}

/* Sets a glyph entry's signed offsets from its text column and row (decode_fullwidth_text passes the column, the
 * row, the spacing and zero). */
void set_descriptor_grid_byte_coordinates(SpritePartTexture *glyph, int width, int height, int column, int row)
{
    int x_offset = (width * column) / 2 - 0x80;
    glyph->offset_x = width * 4 + x_offset;
    glyph->offset_y = height * (row + 0x10) - 0x80;
}

/* Store the global value. */
void set_message_mode(int value)
{
    message_handler_mode = value;
}

/* Clear both global values. */
void reset_message_command_queue(void)
{
    message_command_write_index = 0;
    message_command_start_index = 0;
}

/* Invoke clear_resident_bitmap_bit with mode two. */
void clear_win_sw0_resident_bit(void) {
    clear_resident_bitmap_bit(sn_win_sw0);
}

/* Sets a glyph entry's palette (its part command's clut) from the low five style bits: 0x7C80 plus the low
 * four, plus 0x80 for style bit 0x10. */
void set_glyph_style_index(SpritePartTexture *glyph, int index)
{
    short packed = (index & 0xF) + 0x7C80;
    packed = packed + ((index & 0x10) << 3);
    glyph->clut = packed;
}

/* Decode one decimal character and advance the text pointer. */
unsigned char *read_decimal_digit_value(unsigned char *text, int *digit) {
    *digit = *text - 0x30;
    return text + 1;
}

/* Format a value right-justified with space padding. */
void format_reversed_decimal_space_padded(int value, unsigned short width, char *buf)
{
    format_reversed_unsigned_decimal(value, width, buf, ' ');
}

/* Return without performing any work. */
void noop_release_notification(void *text) {
}

/* Update the object when its pointer is non-NULL. */
void flag_optional_object_for_removal(void *object)
{
    if (object != 0) {
        flag_object_for_removal(object);
    }
}

/* Update the object when its pointer is non-NULL. */
void flag_optional_object_for_removal_b(unsigned short *object) {
    if (object != 0) {
        flag_object_for_removal(object);
    }
}

/* Return without performing any work. */
void noop_display_setup_hook(void) {
}

/* Clear the first word of the global state. */
void clear_card_server_initialized_flag(void) {
    card_server_initialized = 0;
}

/* Create an object task with mode zero. */
void *create_resource_transition_for_descriptor_check(struct ObjectNodeHeader *object)
{
    return scene_create_resource_transition(object, 0);
}

/* Create an object task with mode one. */
void *create_resource_transition_card(struct ObjectNodeHeader *object) {
    return scene_create_resource_transition(object, 1);
}

/* Create an object task with mode two and return it. */
void *create_resource_transition_task(struct ObjectNodeHeader *owner)
{
    return scene_create_resource_transition(owner, 2);
}

/* Initialize four embedded records and then the containing object. */
void build_menu_backdrop_display_buffers(SevenEntryMenuBackdropBody *backdrop)
{
    build_ellipse_glow_commands(&backdrop->ellipse_glow.commands);
    build_menu_backdrop_corner_glow(&backdrop->upper_glow.commands);
    build_menu_backdrop_corner_glow_mirrored(&backdrop->lower_glow.commands);
    init_tpage_prims(backdrop->tile_page_commands);
    layout_menu_backdrop_display_entries(backdrop);
}


/* Link entries using the fixed index table and limit seven; returns the chain. */
void *link_menu_backdrop_display_nodes(struct AnimatedPanelLink **entries)
{
    return build_reverse_indexed_chain(entries, menu_backdrop_link_indices, 7);
}

/* Store a word through the supplied pointer. */
void set_menu_backdrop_owner(struct ObjectNodeHeader **dest, struct ObjectNodeHeader *owner)
{
    *dest = owner;
}

/* Return without performing any work. */
void noop_selection_menu_animation_idle(AnimatedSelectionMenuBody *unused) {
}

/* Sort operands are addresses of entry-pointer slots. The caller supplies the slot width. */
s32 compare_selection_menu_entry_order(u8 *left, u8 *right)
{
    AnimatedSelectionEntry *const *left_entry =
        (AnimatedSelectionEntry *const *)left;

    AnimatedSelectionEntry *const *right_entry =
        (AnimatedSelectionEntry *const *)right;

    return (*left_entry)->display->block->fields.depth
         - (*right_entry)->display->block->fields.depth;
}

/* Lists the primary actor and its familiars in the menu and keeps their count. */
void initialize_menu_record_value(AnimatedSelectionMenuBody *menu) {
    menu->count = list_menu_actor_records_with_primary(menu->actors);
}

/* Return the actor of the selected menu entry. */
ActorRecord *read_selected_menu_entry_word(ObjectNodeHeader *object)
{
    AnimatedSelectionMenuBody *menu = NODE_BODY(object);
    int index = menu->selected_index;
    return menu->actors[index];
}

/* Return the familiar slot of the selected actor, or two for the primary actor. */
s32 resolve_selected_menu_entry(ObjectNodeHeader *object)
{
    return get_menu_actor_index(read_selected_menu_entry_word(object));
}

/* Calls handle_selection_menu_input with object. */
void handle_selection_menu_object_input(MenuSelectionBody *menu)
{
    handle_selection_menu_input(menu);
}

/* Leading handler of a node body; it takes the node update callback's (body, position, sprite):
 * advance_gauge_ramp_and_decay passes position and sprite on to the next stage. */
struct VtableObj {
    void (*func)(struct VtableObj *object, void *position, void *sprite);
};

/* Node update callback: invoke the body's leading function pointer with the body, position and sprite. */
void invoke_leading_object_callback(struct VtableObj *object, struct ObjectPosition *position, struct SpriteFrameState *sprite)
{
    object->func(object, position, sprite);
}


/* Link entries using the fixed index table and limit 0x11. */
void *link_selection_menu_entries(struct MenuSelectionWidgets *entries)
{
    return build_reverse_indexed_chain(entries, selection_menu_link_indices, 0x11);
}

/* Pass the saved value when enabled, or zero otherwise. */
struct ObjectNodeHeader *submit_enabled_saved_display_value(struct ObjectNodeHeader *unused_owner, s32 unused_argument) {
    int value = 0;
    if (saved_value_output_enabled != 0) {
        value = selection_menu_saved_value;
    }
    return create_gauge_with_selection_menu(value);
}


/* Calls run_deferred_callbacks with & town_movie_callback_list. */
void run_town_movie_callbacks(void)
{
    run_deferred_callbacks(&town_movie_callback_list);
}

/* Calls run_deferred_callbacks with town_transition_callback_list. */
void run_town_transition_callbacks(void)
{
    run_deferred_callbacks(&town_transition_callback_list);
}

/* Calls file_load_com with & direct_load_resource_descriptor. */
void load_direct_resource_descriptor(void)
{
    file_load_com(&direct_load_resource_descriptor);
}

/* Mark the object when its callback is update_staged_motion_effect. */
void mark_staged_motion_effect_complete(ObjectNodeHeader *object) {
    if (object->update_callback == update_staged_motion_effect) {
        CdCueEffectBody *effect = NODE_BODY(object);

        effect->completion = 1;
    }
}

/* Mark the sine motion node's body when the node's callback is update_sine_motion_effect. */
void mark_sine_motion_effect_complete(ObjectNodeHeader *node)
{
    if (node->update_callback == update_sine_motion_effect) {
        SineMotionBody *effect = NODE_BODY(node);

        effect->trigger = 1;
    }
}

/* Mark the fade node complete when its callback is update_fade_in_out_effect (init_fade_in_out_effect installs it). */
void mark_fade_in_out_effect_complete(ObjectNodeHeader *object) {
    if (object->update_callback == update_fade_in_out_effect) {
        CdCueEffectBody *effect = NODE_BODY(object);

        effect->completion = 1;
    }
}

/* Mark the object when its callback is update_color_fade_effect. */
void mark_color_fade_effect_complete(ObjectNodeHeader *object)
{
    if (object->update_callback == update_color_fade_effect) {
        CdCueEffectBody *effect = NODE_BODY(object);

        effect->completion = 1;
    }
}

/* Trigger the cue sequence only while its callback owns this node. */
void mark_timed_animation_sequence_complete(ObjectNodeHeader *node)
{
    if (node->update_callback == play_timed_animation_sequence) {
        CdCueSequenceBody *sequence = NODE_BODY(node);

        sequence->trigger = 1;
    }
}

/* Process a record with command six and finish the update. */
void submit_cd_command_six_and_drain(CdReadCommand *descriptor)
{
    Control_CD(CdlReadN, descriptor, 0);
    drain_cd_command_queue();
}


/* Pass the low 16 flag bits to the event handler and return its signed halfword result. */
short SD_Call(int flags)
{
    return enqueue_audio_command(flags);
}

/* Stores the CD playback scale in g_volume_scale[2] and reapplies the scaled stream volume. */
void sound_set_cd_playback_volume_scale(s16 value)
{
    g_volume_scale[2] = value;
    apply_scaled_cd_stream_volume();
}

/* Stores the signed 16-bit value in g_volume_scale[0] for primary voice gain scaling. */
void sound_set_voice_gain_scale(s16 value)
{
    g_volume_scale[0] = value;
}

/* Return zero. */
int func_800542A4(void)
{
    return 0;
}

/* Return 0x5F for mode one and 0x7F otherwise. */
int select_audio_mode_attenuation(int mode)
{
    if (mode == 1) {
        return 0x5F;
    }
    return 0x7F;
}

/* Return without performing any work. */
void func_800555FC(void) {
}

/* Return without performing any work. */
void func_80055604(void) {
}

/* Stops the voices selected by the incoming packed key and channel. */
void stop_matching_effect_voices(s32 packed_key, s32 packed_channel)
{
    audio_stop_matching_effect_voices(packed_key, packed_channel);
}

/* Clear the global halfword. */
void clear_audio_command_queue(void) {
    audio_command_queue[0] = 0;
}

/* Initialize the state record's values and two counters. */
void initialize_audio_ramp_defaults(SoundTask *task) {
    task->ramp_level = 0x80;
    task->ramp_mode = 3;
    task->fade_mode = 0;
    task->fade_in_step = 0xA;
    task->fade_out_step = 0xA;
}

/* Return without performing any work. */
void func_80055CEC(void) {
}

/* Return without performing any work. */
void func_80055E6C(void) {
}

/* Return without performing any work. */
void noop_voice_start_notification(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3, s32 unused_arg4) {
}

/* Return without performing any work. */
void noop_channel_control_notification(s32 kind, s32 channel, s32 value) {
}

/* Return without performing any work. */
void func_80056D3C(void) {
}

/* Return without performing any work. */
void noop_midi_aftertouch(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2) {
}

/* Return without performing any work. */
void noop_midi_channel_pressure(s32 unused_arg0, s32 unused_arg1) {
}

/* Invoke audio_tick_sequence_tracks when the global flag is set. */
void tick_enabled_sequence_tracks(void) {
    if (audio_sequence_active[0]) {
        audio_tick_sequence_tracks();
    }
}

/* Return without performing any work. */
void func_800587F8(void) {
}

/* Pack the low bytes of four values into a word, most significant byte first. */
unsigned int pack_big_endian_word(int byte_3, int byte_2, int byte_1, int byte_0)
{
    unsigned int packed;

    packed = byte_3 & 0xFF;
    packed = packed << 8;
    packed = packed + (byte_2 & 0xFF);
    packed = packed << 8;
    packed = packed + (byte_1 & 0xFF);
    packed = packed << 8;
    packed = packed | (byte_0 & 0xFF);
    return packed;
}

/* Pack two low bytes into a halfword value. */
int pack_big_endian_halfword(int high, int low)
{
    return ((high & 0xFF) << 8) | (low & 0xFF);
}

/* Add delta to the pointed-to counter and return its new value. */
int add_to_sequence_counter(int *counter, int delta)
{
    *counter += delta;
    return *counter;
}

/* An empty hook. Its one caller, w_8005947C, passes it the masked status byte. */
void noop_sequence_status_hook(u8 status) {
}

/* Invokes service_audio_timer with no arguments. */
void service_audio_timer_callback(void)
{
    service_audio_timer();
}

/* Store the first word of the global state. */
void set_audio_timer_state(int value) {
    audio_slot_service_word[0] = value;
}

/* Invoke sound_run_guarded_sequence_update when the global value is nonzero. */
void run_enabled_sound_sequence_update(void)
{
    if (audio_timer_update_enabled.value) {
        sound_run_guarded_sequence_update();
    }
}


/* Clear the global byte flag. */
void audio_disable_mono_mix(void) {
    audio_force_center_pan[0] = 0;
}

/* Return without performing any work. */
void noop_audio_init_hook(u8 *unused_data, s32 unused_arg1, s32 unused_arg2) {
}

/* Run the three initialization routines in order. */
void shut_down_spu_audio(void)
{
    audio_reset_all_voices();
    reset_sound_slots();
    SpuQuit();
}

/* Store the global halfword value. */
void set_sound_flag_update_suppression(short value) {
    audio_voice_drain_suppressed[0] = value;
}

/* Invokes drain_ready_sound_voice_flags with no arguments. */
void flush_pending_sound_voice_flags(void)
{
    drain_ready_sound_voice_flags();
}


/* Run both setup routines with mode one. */
void enable_spu_reverb(void) {
    SpuReserveReverbWorkArea(1);
    SpuSetReverb(1);
}

/* Set the reverb depth of both channels, each given in steps of 256. */
int set_reverb_depth(short x, short y) {
    SpuReverbAttr attributes;
    int scaled_x = x;
    int scaled_y = y;

    attributes.mask = 6;
    scaled_x = scaled_x << 8;
    scaled_y = scaled_y << 8;
    attributes.depth.left = scaled_x;
    attributes.depth.right = scaled_y;
    return SpuSetReverbModeParam(&attributes);
}


/* Return the first word of the global state. */
int read_sequence_tempo_step(void) {
    return sequence_tempo_step[0];
}

extern void audio_apply_channel_control(short a0, int a1, int a2);

/* Send command seven for the indexed entity with a seven-bit value. */
void set_audio_channel_volume_control(int unused, short index, int value)
{
    audio_apply_channel_control(index, 7, value & 0x7F);
}

extern void audio_apply_channel_control(short a0, int a1, int a2);

/* Send command ten for the indexed entity with a seven-bit value. */
void set_audio_channel_pan_control(int unused, short index, int value)
{
    audio_apply_channel_control(index, 10, value & 0x7F);
}

/* Return without performing any work. */
void func_8005C980(void) {
}

/* Return without performing any work. */
void func_8005C988(void) {
}

/* Return without performing any work. */
void func_8005C990(void) {
}

/* Return without performing any work. */
void func_8005C998(void) {
}

/* Return without performing any work. */
void func_8005C9A0(void) {
}

/* Forward two signed halfword values to sound_set_spu_master_volume. */
void set_spu_master_volume_pair(s16 first, s16 second) {
    sound_set_spu_master_volume(first, second);
}

/* Invokes audio_reset_and_release_sequence_banks with no arguments. */
void reset_and_release_audio_sequence_banks(void)
{
    audio_reset_and_release_sequence_banks();
}

/* Forward the low bytes of three values to set_cd_ext_reverb_or_mix. */
void submit_audio_driver_byte_command(s32 first, s32 second, s32 third)
{
    set_cd_ext_reverb_or_mix(first, second, third);
}

/* Forward a byte code and two signed halfword values to set_spu_cd_or_ext_volume. */
void submit_audio_driver_scaled_pair(unsigned char code, short first, short second)
{
    set_spu_cd_or_ext_volume(code, first, second);
}

/* Forward the value as a signed halfword to key_off_active_voices. */
void dispatch_audio_driver_halfword_flags(s32 value)
{
    key_off_active_voices(value);
}


/* Calls _SpuInit with 0. */
void initialize_spu_default(void)
{
    _SpuInit(0);
}


/* Clear bits 0x0F000000 and set bit 0x20000000 in the global target word. */
void _spu_FsetDelayW(void)
{
    volatile int *flags = spu_delay_register_pointer[0];

    *flags = (*flags & 0xF0FFFFFF) | 0x20000000;
}


/* Clear bits 0x0F000000 and set bits 0x22000000 in the global target word. */
void _spu_FsetDelayR(void)
{
    volatile int *flags = spu_delay_register_pointer[0];

    *flags = (*flags & 0xF0FFFFFF) | 0x22000000;
}


/* Install the callback for DMA channel four. */
void set_dma_channel_4_callback(void (*callback)(void))
{
    DMACallback(4, callback);
}

/* Test the reverb enable bit of the control register. */
s32 is_tone_parameter_flag_set(void) {
    if (spu_registers[0x1AA / 2] & 0x80)
        return 1;
    return 0;
}

/* Forward two values with fixed trailing arguments 0xCC and 0xCD. */
s32 set_reverb_voice_mask(s32 first, s32 second) {
    return update_spu_register_pair(first, second, 0xCC, 0xCD);
}

/* Invoke read_spu_register_pair with values 0xCC and 0xCD. */
s32 get_reverb_voice_mask(void)
{
    return read_spu_register_pair(0xCC, 0xCD);
}

/* Update an object and pass its first word to the mode-one handler. */
void apply_voice_attributes_and_key_on(SpuVoiceAttr_ *attributes)
{
    apply_spu_voice_attributes(attributes);
    SpuSetKey(1, attributes->voice);
}

