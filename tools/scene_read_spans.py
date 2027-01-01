"""Check scene, movie, sprite and sound reads against disc tables and readers."""

from hashlib import sha256
import os
import struct
from pathlib import Path

from tools.build.retail_spans import FILES
from tools.decoded.lz import decode
from tools.gate.disc_slice import Disc
from tools.monster_bank_loads import registered_body_matches

SCENE = 'scene_resource_read'
MOVIE = 'movie_overlay_read'
TRANSITION = 'transition_resource_read'
INDEXED_SPRITES = 'indexed_sprite_bundle_read'
TOWN_TEXTURES = 'town_texture_read'
TOWN_CHARACTERS = 'town_character_resource_read'
TOWN_CHUNKS = 'town_map_chunk_read'
TOWN_SETUP = 'town_setup_resource_read'
TOWN_BUILDINGS = 'town_building_resource_read'
TOWN_MAP_FILES = 'town_map_file_read'
TOWN_HOME_CACHE = 'town_home_cache_read'
TOWN_STAGED_CACHE = 'town_staged_cache_read'
TOWN_DEFAULT_SCENE = 'town_default_scene_read'
TOWN_DOOR_SCENE = 'town_door_scene_read'
TOWN_TRANSITION_SCENE = 'town_transition_scene_read'
TOWN_SCRIPT_SCENE = 'town_script_scene_read'
TOWN_SCRIPT_CACHE = 'town_script_cache_read'
TOWN_MINIGAME_MODULE = 'town_minigame_module_read'
TOWN_RUNTIME_RESOURCES = 'town_runtime_resource_read'
TOWN_CATALOG_MODULE = 'town_catalog_module_read'
TOWN_CATALOG_TEXTURE = 'town_catalog_texture_read'
FLOOR_IMAGES = 'dungeon_floor_image_read'
FLOOR_LAYOUTS = 'dungeon_floor_layout_read'
FLOOR_CHUNKS = 'dungeon_floor_chunk_read'
FLOOR_SPAWNS = 'dungeon_floor_spawn_table_read'
FLOOR_MODULE_READ = 'dungeon_floor_module_read'
DUNGEON_STARTUP_READ = 'dungeon_startup_resource_read'
FLOOR_PACKAGE_READ = 'dungeon_floor_package_read'
CALLBACK_MODULE_READ = 'dungeon_callback_module_read'
SPELL_MODULE_READ = 'dungeon_spell_module_read'
FLOOR_CATEGORIES = (FLOOR_IMAGES, FLOOR_LAYOUTS, FLOOR_CHUNKS)
EFFECT_BANK = 'sound_effect_bank_read'
SOUND_SET = 'sound_set_read'
SOUND_STREAM = 'sound_stream_read'
AUDIO_CATEGORIES = (EFFECT_BANK, SOUND_SET, SOUND_STREAM)
CATEGORIES = {SCENE, MOVIE, TRANSITION, INDEXED_SPRITES, TOWN_TEXTURES, TOWN_CHARACTERS, TOWN_CHUNKS, TOWN_SETUP,
              TOWN_BUILDINGS, TOWN_MAP_FILES, TOWN_HOME_CACHE, TOWN_STAGED_CACHE,
              TOWN_DEFAULT_SCENE, TOWN_DOOR_SCENE, TOWN_TRANSITION_SCENE, TOWN_SCRIPT_SCENE,
              TOWN_SCRIPT_CACHE, TOWN_MINIGAME_MODULE,
              TOWN_RUNTIME_RESOURCES, FLOOR_SPAWNS, FLOOR_MODULE_READ,
              CALLBACK_MODULE_READ,
              DUNGEON_STARTUP_READ, FLOOR_PACKAGE_READ, SPELL_MODULE_READ, TOWN_CATALOG_MODULE,
              TOWN_CATALOG_TEXTURE, *FLOOR_CATEGORIES, *AUDIO_CATEGORIES}
INDEXED_SPRITE_CONTAINERS = ('dungeon', 'town', 'town')
VOLUMES = {'main': 'MAIN/MAIN.BIN', 'town': 'TOWN/TOWN.BIN',
           'dungeon': 'DUNGEON/DUNGEON.BIN', 'ovmovie': 'OVMOVIE.BIN'}
SECTOR_BYTES = 2048
TOWN_ENGINE_DELTA = 0x8007D760
TOWN_ENGINE_BYTES = 0x60000
TOWN_DEFAULT_SCENE_DESCRIPTOR = 0x800812F8
TOWN_SCENE_BASE = 0x80016000
TOWN_MINIGAME_BASE = 0x80020000
# A zero address field lets the script cache supply the destination.
TOWN_READ_DESTINATIONS = {TOWN_DOOR_SCENE: TOWN_SCENE_BASE, TOWN_TRANSITION_SCENE: TOWN_SCENE_BASE,
                          TOWN_SCRIPT_SCENE: TOWN_SCENE_BASE, TOWN_SCRIPT_CACHE: 0x80000000,
                          TOWN_MAP_FILES: 0x80000000, TOWN_HOME_CACHE: 0x80000000,
                          TOWN_STAGED_CACHE: 0x80000000,
                          TOWN_MINIGAME_MODULE: TOWN_MINIGAME_BASE}
TOWN_SQUARE_SECTORS = 19
TOWN_SQUARE_GROUPS = 0x8001B314
TOWN_SQUARE_MAPS = (0x8001BEA4, 0x8001C174)
TOWN_SQUARE_SHA256 = '9a4680ae7e4b9cca20dc80fec243bd2c8ee58d12bb8b1a30a9c704cd1cf283b6'
TOWN_DOOR_CALLBACK_ID = 80
TOWN_DOOR_INITIALIZER_SLOT = 0x800D3950 + 4 * TOWN_DOOR_CALLBACK_ID
TOWN_DOOR_INITIALIZER = 0x800A06A4
# Each room has a door in a building rectangle active in a captured Square state.
TOWN_SQUARE_ROOMS = frozenset({
    1, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
    22, 23, 24, 25, 26, 27, 28, 29, 32, 33, 34, 35, 36, 43, 44,
})
# The active doors in these room modules were used after entering from Square.
TOWN_INTERIOR_DOORS = {6: (43, 0x80017BC8), 42: (9, 0x80017778)}
# The room 11 spawns share an inverted progression flag. Other surveyed doors
# use the constant true bitmap entry.
TOWN_SQUARE_BITMAP_REQUIREMENTS = {11: (3512, 1)}
TOWN_DOOR_ENGINE_READERS = (
    ('Town spawn walker and spawner', 0x8009CEE8, 3492,
     'c2981f60ca0aeafe3fc446c8dbc16f679b93ac59a33059f6fb2852d9a729d7f2'),
    ('Town door initializer, state handlers and map dispatch', 0x800A0668, 1404,
     '2d9cbf174783e20035ab0957d8253f569c3e1a8bec697d17c8760e1472d09a77'),
    ('can_player_use_door', 0x800A0F10, 140,
     '4775a628d64f03caee2dd75031bb112bc40328f0c9b98944e71a8a6ad374cfe4'),
)
TOWN_SCENE_EXEC_READERS = (
    ('change_map', 0x8003BAF8, 572, '13d02c723925853211e0c2ea7b3d7e18c3b558b0bf60116dd35ece3591f6ec5a'),
    ('commit_map_change_state', 0x8003BD34, 72,
     '5f410badebb8bf89c53080ee691be88976ba22bf14e2dc75fe329ef9c787f64a'),
    ('resource_load_current_optional_descriptor', 0x80053C6C, 56,
     '5579d8d028c32b36bd839c22584f5e9e8622628a195246d1bbe1eb11745a535e'),
    ('submit_cd_command_six_and_drain', 0x80053C3C, 48,
     'e81bf66fb475a6216849a3722162352e53434809e54921925ec8fca8b3f735fd'),
)
CD_TRANSFER_READERS = (
    ('Control_CD', 0x8003E4FC, 528, '190fa2e197c04e818aed8bfb7282e1542ca557600ea27dfbb90cce7e1080da7a'),
    ('CD command enqueue', 0x8003E408, 48, 'fb900cf4e66352e213db4c28a08819e322afeb9e63b02982f13080bf8922f558'),
    ('CD command six transfer', 0x8003E9EC, 144,
     '6069f43f55d21c24c61eafbd90aa0bf5902ccb194120be04a809f8679fe1ce5d'),
)
# The transition loads the texture first, then replaces it with the data read.
TRANSITION_DESCRIPTORS = (0x8007164C, 0x80071644)
TRANSITION_READERS = (
    ('begin_transition_texture_read', 0x8004EB3C, 80,
     'c727c82e2cc971c1a1f0493bc59a615c2831b6ee69ca0f1b55d2dddaa9b55d5c'),
    ('scene_begin_transition_data_read', 0x8004EB8C, 80,
     '1a1ee0bd305e50a6d99edd35b93804af75e7ea9be59fc5ea01f0abaef01023d2'),
    ('load_transition_image_and_begin_data_read', 0x8004ED00, 92,
     'bebe888edc5023dbde3f4b4f517c15086d65cb0b55848c32ebbc61d752261815'),
    ('scene_create_resource_transition', 0x8004EDA8, 136,
     'fc3d8ecad1675ecd3f380c44cc858a328170c0974e599ca82ab82d26b8739ca2'),
)
FILE_LOAD_COM_WITNESS = (0x80041284, 192, '26a0d36ed202a86af9c50c7244be3f618932997337e319979dd12e72b3e138ed')
TOWN_TRANSITION_MAP = 0x8006AEC4
TOWN_PRIMARY_HOME_MAPS = 0x8006AFE8
TOWN_HOME_MAPS = 0x8006AFF4
TOWN_HOME_VALUES = 0x8008925C
TOWN_TRANSITION_READER = (
    'dispatch_town_transition', 0x8003B470, 468,
    '5e4efa7260b3cb4942519cc49349dc999fed4aeca76ca4800f0cbaa273ee5991',
)
TOWN_TRANSITION_READERS = (
    TOWN_TRANSITION_READER,
    ('Town home rank selectors', 0x8003B9E8, 240,
     '2d4fa243406704e09d7f899db819a4b96e2cc3aeba6ef53628cc5954352f6d8c'),
)
TOWN_MINIGAME_DESCRIPTORS = (0x800D4740, 0x800D4748, 0x800D4750)
TOWN_SERVICES = 0x800D3CC8
TOWN_MAP_CHANGE_SERVICE = (128, 0x800C24C8)
TOWN_SCRIPT_MAPS = 0x800D4758
TOWN_SCRIPT_MAP_ROOMS = (53, 54, 53, 53, 53)
START_CD_READ_WITNESS = (0x80053CFC, 108, '6c4a1361e72de49e2256e78ae1cc5a188116456864e2a71c4dea688c3f317156')
TOWN_SCRIPT_EXEC_READERS = (
    ('script opcode table', 0x8006AA90, 356, '962492b4afdabbcc082fa8be2e8277dec2340fad6c497924fe9cfa997841d77a'),
    ('script_set_variable_a', 0x80039FC0, 92, '1b4fc0f3157458d9a7cc06f99fa37f735d9e9132d0b21ff9b6ba36f45c600d20'),
    ('script_call_service', 0x80039DBC, 96, '372ab1435d18db88b86bcafe4607ac082e9c5f4d21667005f253f5f20ec48a2f'),
    ('set_script_text_pointer', 0x80034F88, 20, '2489ea703f8c4147724d421e1825070471c37087a3266f37c94c400493fe3887'),
    ('read_cd_data_and_wait', *START_CD_READ_WITNESS),
)
TOWN_CACHE_ENGINE_READERS = (
    ('init_town_resource_context', 0x8009D5C0, 380,
     'c755c27a3fa34425d8a0428c5f02224738896dfbb21ba30fe32d9a3d580ac5df'),
    ('Town cache lookup, allocation and activation', 0x8008AF2C, 556,
     'cbfaa22a69786c092a635dff608135517343dacee93328e7706c1472c17cecba'),
    ('ensure_packed_resource_list', 0x8008B23C, 128,
     'e6b00ff2860fe6abbd07d8f7495248548620f37a6717a3c898c87e88b3633c02'),
)
TOWN_SCRIPT_ENGINE_READERS = (
    *TOWN_CACHE_ENGINE_READERS,
    ('change_map_of', TOWN_MAP_CHANGE_SERVICE[1], 52,
     '17b305d431d14ad828bd365d07796b193b46dbb33990cb68cfc856b2f28396c6'),
)
# The installed object-set record supplies the CD descriptor and resource end.
# The placement-pinned initializer supplies the start of the cache buffer.
TOWN_SCRIPT_CACHE_WITNESSES = {
    52: (0x80017420, 0x800176F0,
         'dbcef7503f9fa65ca2d1207caa32f55e6f268f3afefd49fa4596ba6b79aeef11',
         'd8c87dc389a7fc926790663ed3a10389685bd3ea7df6b0786b2d0dd89eb8ab54'),
    53: (0x80017790, 0x80017B60,
         '51caeddce20c9c824aeb0acea51e6d10701ef7905a4d8ef684160b4df48ab81f',
         '45a525b6a9e4d50a7ce107260f20bb0041d5ffd012b62b7aad132438754cc1f1'),
    54: (0x80017420, 0x800176E8,
         'f4c4c7249ddd28c998d84dfb67fa18e26a2b1581f4b4f7d7b8163bf22dec4129',
         'e1d93d2c38355c85fde7d700499080257dc947bf8f8480393bb65d73609fc432'),
}
# The scene services call the minigame, race and casino loaders before starting the activity.
TOWN_MINIGAME_SERVICES = {
    101: 0x800C22D8, 102: 0x800C230C, 129: 0x800C2340, 176: 0x800C2374,
    123: 0x800C23DC, 124: 0x800C2410, 100: 0x800C2478, 178: 0x800C24A0,
}
TOWN_RESOURCE_CATALOG = 0x800CF838
TOWN_MAP_VARIANTS = (0x800d2fb4, 67 * 32)
TOWN_CHUNK_TABLES = (0x800d1bfc, 0x800d20cc - 0x800d1bfc)
TOWN_RUNTIME_TABLE = 0x80080ef8
TOWN_RUNTIME_COUNT = 37
TOWN_RUNTIME_BLOCK_BYTES = 32 * 128 * 2
TOWN_CATALOG_DESCRIPTOR = 0x80080b9c
TOWN_CATALOG_BASE = 0x8011ac98
TOWN_CATALOG_SECTORS = 49
TOWN_CATALOG_COUNT = 50
TOWN_CATALOG_TEXTURE_SECTORS = 8
TOWN_CATALOG_PALETTE_BYTES = 256 * 2
TOWN_CATALOG_PIXEL_BYTES = 64 * 128 * 2
TOWN_CATALOG_POINTERS = 0x80126d44
TOWN_CATALOG_RESOURCES = 0x80126bb4
TOWN_CATALOG_HANDLERS = 0x80126b34
TOWN_CATALOG_EXEC_READERS = {
    'load_scene_texture_and_data': (
        0x80050ff4, 172, 'fcde2c94ba265c13c9fd847809308cf16d70f91dfb35623b44e134446cd570d7',
    ),
    'load_scene_and_create_catalog_display': (
        0x800510a0, 60, 'c5846be4eabaf1907ec75ae0addee1caddc4eab75f0f6f942c40af7c143f4efd',
    ),
    'start_scene_load_task': (
        0x80051164, 80, 'c4761869ec12e10c29831086ffb4ef057ca4760406bf72a2e76754e6b70fe0ec',
    ),
}
TOWN_CATALOG_MODULE_READERS = {
    'update_catalog': (
        0x80126704, 180, 'd224ffe3a587e4c59f5975533d385da0d00fd09f4dd77230df58750d3111ce26',
    ),
    'create_catalog_display_node': (
        0x80126890, 204, 'a354910599f9d2e48a3e357b7ef33401e7bf63e0440ae0d394693ebe84d29d28',
    ),
    'is_catalog_entry_available': (
        0x80123200, 56, '7844b4eb139a849aaf011808d3d71d6283ab8332097af346920e93c22b0a157f',
    ),
    'handle_catalog_grid_input': (
        0x801249a0, 884, 'af4c57090804b907c2dee121d9ad57687a11f31e633d65469dd1857f1e896004',
    ),
    'handle_catalog_detail_input': (
        0x80124f98, 1108, '5d79c81227bf11171f567adadd787220bb615a42b70dc1e514249a9ce91affaa',
    ),
    'load_catalog_detail_texture': (
        0x80124db0, 368, 'a11c53c0d58d6419a471dfaa1f7c8db8b39fdeecaf6986531b82baaeff6aecc5',
    ),
    'load_catalog_adjacent_detail_texture': (
        0x801254d8, 388, '2ed126c60259ca8b8083c8098751bae5f3e791c6d94d474ba2f0272a46bc4d7c',
    ),
}
# update_catalog runs the handlers for grid input, detail load, detail input
# and adjacent detail load from its first dispatch table.
TOWN_CATALOG_PHASES = {1: 'handle_catalog_grid_input', 5: 'load_catalog_detail_texture',
                       8: 'handle_catalog_detail_input', 12: 'load_catalog_adjacent_detail_texture'}
TOWN_SETUP_DESCRIPTORS = (
    # load_town_scene reads two resident and two Town engine descriptors.
    ('slus', 0x80080ea0, 'town'),
    ('slus', 0x80080e28, 'main'),
    ('town', 0x800d1d54, 'town'),
    ('town', 0x800d1e7c, 'town'),
    # load_town_start_resources reads the two movie setup assets.
    ('slus', 0x80080ed0, 'town'),
    ('slus', 0x80080ed8, 'town'),
)
# The transition loads the building resources, then the building tiles.
# Each descriptor encodes its fixed RAM destination.
TOWN_BUILDING_DESCRIPTORS = (
    (0x800D1B64, 0x8011AC98),
    (0x800D1BF4, 0x80162004),
)
TOWN_BUILDING_READERS = (
    ('load_resource_data', 0x800B9890, 36,
     '12b34122f23f0233544da4fb546658aee50826798bc3c24eb0e0e6415549d286'),
    ('load_and_apply_town_building_tiles', 0x800B98B4, 228,
     'd1df527d4a6c9fafe804a4a7a36b4a6ec71897435886fcdcc34f8bcf9696c984'),
)
TOWN_DISPATCH_RECORDS = 0x8006CE80
TOWN_MAP_FILE_BUILDER_ENTRY = 12
TOWN_MAP_FILE_LOADER_ENTRY = 23
TOWN_MAP_FILE_LIST = 0x800718E4
TOWN_MAP_FILE_VARIANT = (3, 16)
TOWN_MAP_FILE_PAIRS = 0x800D1A0C
TOWN_MAP_FILE_ROOM_PAIRS = {
    21: (12, (0x800D1D9C, 0)),
    20: (11, (0x800D1D94, 0)),
    15: (8, (0x800D1D7C, 0)),
    22: (4, (0x800D1D4C, 0x800D1E7C)),
    14: (1, (0x800D1D34, 0)),
    32: (2, (0x800D1D3C, 0)),
    19: (3, (0x800D1D44, 0)),
    27: (6, (0x800D1D74, 0)),
    36: (36, (0x800D1E6C, 0)),
    23: (32, (0x800D1E4C, 0)),
    13: (17, (0x800D1DF4, 0)),
    16: (9, (0x800D1D84, 0)),
    18: (14, (0x800D1DAC, 0)),
    33: (10, (0x800D1D8C, 0)),
    11: (28, (0x800D1E2C, 0)),
    12: (26, (0x800D1E1C, 0)),
    17: (13, (0x800D1DA4, 0)),
    43: (30, (0x800D1E3C, 0)),
    10: (34, (0x800D1E5C, 0)),
    8: (29, (0x800D1E34, 0)),
    7: (18, (0x800D1DFC, 0)),
    9: (25, (0x800D1E14, 0)),
    6: (31, (0x800D1E44, 0x800D1E84)),
    42: (27, (0x800D1E24, 0)),
}
# Assign group IDs in first-observed order, skipping empty slots and repeated files.
TOWN_MAP_FILE_DESCRIPTORS = tuple(dict.fromkeys((
    0x800D1D1C, 0x800D1D24, 0x800D1D2C, 0x800D1DE4, 0x800D1E7C,
    *(address for _, files in TOWN_MAP_FILE_ROOM_PAIRS.values() for address in files if address),
)))
TOWN_MAP_FILE_BUILDER = (
    'build_map_variant_entry_list', 0x800B94FC, 732,
    'b777981235faac713af2876570b5867c886266b4d3234a7bfda1c60e9c69606e',
)
TOWN_MAP_FILE_EXEC_READERS = (
    ('run_dispatch_entry_callbacks', 0x80040F2C, 176,
     'ae79554f71125db461af4eac28b5e6758d12349548c7e869d1bf06a542ae2065'),
    ('load_object_scene_dispatch_resources', 0x80043D04, 180,
     '4d04ae30a5a544fdb17df0014d9470af1957d4b1618aeebfca7f95f6ce5e2bb8'),
    ('load_dispatch_entry_files', 0x800411FC, 136,
     '2ede52c8e1b06e25459db064a449417d06f0ed3654a46de3ebefc7b6348b36aa'),
    ('file_load_com', *FILE_LOAD_COM_WITNESS),
)
TOWN_HOME_CACHE_EXEC_READERS = (
    TOWN_TRANSITION_READER,
    ('change_map_by_home_rank', 0x8003BA24, 60,
     '690c7a13b7e081592ddad7db28f25f9e09063a01ef9f712b2a9de58dd649d616'),
    ('read_cd_data_and_wait', *START_CD_READ_WITNESS),
)
TOWN_HOME_CACHE_ROOM = 3
TOWN_HOME_CACHE_REQUEST_KEY = (1, 3, 0)
TOWN_HOME_CACHE_SOURCE_RECORDS = (0x800183D8, 0x800183F4, 0x80018410)
TOWN_HOME_CACHE_BUFFER = 0x8001EE40
TOWN_HOME_CACHE_MODULE_WITNESS = (20 * SECTOR_BYTES,
                                  '8186b09c5faba8aacaf5d477f1ad947864ad649bfeca3df92de327d6e981ad91')
TOWN_HOME_CACHE_PAYLOAD_SHA256 = '67472bb20530f15e7fcd438600d59db5186f7a40d61667d55f4dcebeb269a7ce'
# Each selected scene uses its room's staged cache key. The source record,
# buffer address and digests pin the initializer inputs in that placement.
TOWN_STAGED_CACHE_WITNESSES = {
    1: (0x80018A4C, 0x8001EE40,
        '8186b09c5faba8aacaf5d477f1ad947864ad649bfeca3df92de327d6e981ad91',
        '682990bc92d2e2ee3fa0783a260abdf3d76ab2c6d89320cc4bca3bad3f0b0f2d'),
    6: (0x800174D8, 0x80017760,
        '9eb68bcb2859b4298811292d5efcafe9d0285551408c0cddb20d3615060b9856',
        '821ea3cd322a094cae3b317e2006b4fc2a1749d2621a77d512552622a90258fa'),
    42: (0x8001757C, 0x80017830,
        '1798f97d7b9a98a59c33f0f8d37a7555067740dd7e5308ab9066cd32217f6bb3',
        'cacb19c56faa4ef9002363f21b598bb992ac7b303707edb73968a6ebe0259236'),
    7: (0x80018D04, 0x80019180,
        '3971aa9b844af081e94e07acbf3399caa6c72269124d780a75979a04c084184a',
        '72a30e457160b8346264b3d301089c462a92a5ce4cb45662eb08e421aed7fecf'),
    8: (0x80017600, 0x80017870,
        '34b762ec52d90260ff6b9154bc0dbe4ea9ccd7c27463f5b9ee878b7673d8f8bb',
        '16558f52bdfa0d1630c81c71535a255fc4b221c9078cd62a2047b6280732ab1d'),
    9: (0x80017494, 0x80017760,
        '2dd901f04c530868da8794504a3a17685d9012ed4d74d6ee5c849d66e844e83e',
        '638c5ed61c0abca893065a55756098ae35897c0263db2d1fd68bf3504a222b2b'),
    10: (0x800179A8, 0x80017C78,
        '6b2e1ca17db5d8a897d616a7bc37c000d7a8672d6d8134f054a9af3c1b8b6cf7',
        '031bcb99994674db6317f9b6342e5ae6e92e590f46aa31d4b80c6830ce28d09a'),
    11: (0x80018FFC, 0x80019678,
        '2dfd1132b73ccc0ff8cad619ef995ff50b10ce7affec73fef5a8bed7b0f2603b',
        'f55ff1f024366580644ae47d021f0f653068c51be44ac9367ce36b3418a4432f'),
    12: (0x8001751C, 0x80017790,
        '6e8934595f2493fb9c8a6068aad5c53f46a428079657d7e8f884c60b218845c0',
        '4a8b8f47cd9cd553c81577df4dd1cb55397dc7c5fc216198a409d9bddac5c20e'),
    13: (0x80018F00, 0x80019720,
        '7e79c557018b4aeff7804556fb2dd0b49924c6eac4ab3fda8871be161de2386d',
        '338b1fdb413c5303f4b9d3ca77a2c2d6c5e4c2cb1071e57b0b30572813c8736e'),
    14: (0x80019830, 0x8001A208,
        '53d4b3dc07ec206771fcf5992a3d2962d1452970c66c8fa57c925b2a1916280b',
        'f981a1263dffb2c78ab1d3feaac2b60413cd00ac47008ba3ca702a149492be9c'),
    15: (0x80017F18, 0x800182D8,
        '160d85ddab4cb915243b6a306ad64379aa2e0a9331fad64c06029bf317df6792',
        '3ac7057aa1689d0fadf3a0ef79e0c63ef2e088a95cc8d293c6bb4d46a741400d'),
    16: (0x8001910C, 0x800195E8,
        'e2b7e63b20760ceeaa3f09accddf32e7210b4e68036c98219a63ec6a54e0dd4c',
        '36ae964b6c2593aa30fb3cf9d39c87697681c83413a30b5b0011e79dcf84ecb9'),
    17: (0x800176F0, 0x80017960,
        '5a01c11eff5653230ca7a7c7639ada95da0a9c92ff0d790bcd1ec1bcc7dce5c5',
        'c3de4e294080fa40666d6a8416fdb1f7d2ee7b83ea772c98c4ec3d2ab987d0a6'),
    18: (0x80017A50, 0x80017D10,
        'a844b27f184728fa192282a4c8668f80082e493803471a7459d0922f791ac926',
        '788687f484b455f191604fea2802229eb7396e879899326d43ac45ef1ace37e0'),
    19: (0x8001826C, 0x80018600,
        '0d2642208b633b2dd87ad2f86583b2eb8a777982c6a652b5837fd2a47b956ff5',
        '815ed7873142af29233cc948d6293728f06707c5a48321bbc0de1b7fbd6e2ed5'),
    20: (0x8001882C, 0x80018D18,
        'b6ddc0b1d10917c6cbf8cfbf54ff57694cd02da953a318b5420f8b71c90d75cc',
        '097558a54338b43b05f9275905b46e70e04b1265dcb2c9914c5e3f3360bd6cc2'),
    21: (0x80018A28, 0x80018F08,
        'd702ed503ef5a39fb49ca201a675f747931de766ba31245f5b822894ca0914c1',
        '8aa37fbd22430a805f5850e0bdc02863747b9b02269846cc71ca13df2f5753c1'),
    22: (0x8001ABB0, 0x8001B638,
        'cee0ee59922cb461d89fa1d44e819f985932947f8e41948737c4f62b84007999',
        'da0e5d8fb8f16ae13d9cba1bbcb44d93bd834d47eff1eb97b7b35d18e0506941'),
    23: (0x8001743C, 0x800176A8,
        'ba3673f5550632aa371c621b7f74726de942f2c0b3377b4b3baaac82777c32fa',
        'd92ceb57ccff387cc45a87e9e44ef0b1de08f583a8e034ab548b5488b3793413'),
    27: (0x800177C8, 0x80017A78,
        '75761cd09b33493cbf8c1ef6654d73ae859cb929a28cecd10b8a5648bdaeb11a',
        '4a511b444c6b53b8e88bb9324ab1ea224e9c2d48d66f2d5cb76a6ad1b8d8931c'),
    32: (0x8001AFD4, 0x8001B8C8,
        '53338e8a1fdcaf281a2df6ed28324160288c79aae96bfcdd5b4e600c2c96d589',
        'e34be196589bbf2feea424b92caed93775b3e4849e7909788b21d61c45d6b4e7'),
    33: (0x800175B0, 0x80017888,
        'dbaafadf8225c497b24abad17edce2669ac938e4d033801d04ad12a297588280',
        '84c6b532efc2b1d414c7e0574fa30863b99cf98c0d53d7d73a4b82afa5cb0d56'),
    34: (0x80018B00, 0x80018FF8,
        '5fee9cb068372c276e82f791d4b53173492d4e37fa65bf55fa71d1c760aeaf02',
        '474ba98b55cd01ed11d1158a4a813ceb9f3fd82437871716ae679ecbeb517458'),
    35: (0x80018B14, 0x800192F0,
        '463a5cbcfb50117b162547a620b25a3629e0dbaa1e4d81217c69d3e6087f6d4f',
        'd8d07efa8443aedd8c24fd6a1793eee654af56231f6ed05437083eb16111f1a4'),
    36: (0x80017AD4, 0x80017D40,
        'caa80216623a9fd72aa8205b6127447d082177b44bef49f67e6184342eb74eee',
        '1fbd21767b6e300dee1eba9909963e1f2fe4d1eab604b91ff23245620cf0781b'),
    43: (0x80017924, 0x80017BB0,
        '2437da80aa2ac5a60584f9b527a9f7c36b7ab9b208a3222bed65d79ed51230b8',
        '3102a06c9ca7b7107cbd9069e08ca853de839e2b15a85e7a7ef29f6b902dd9ca'),
}
# Square preload keys use the second group range, above the door room IDs.
TOWN_SQUARE_CACHE_GROUP_BASE = 0x100
TOWN_SQUARE_CACHE_BUFFER = 0x8001DCD0
TOWN_SQUARE_CACHE_WITNESSES = {
    5: (0x8001B3D8, '0f87e498857878431075106da06dd3dac35d1c37ac12ed7d0ef75d878c87e088'),
    31: (0x8001B790, '0289a33cc874178f4b57c1f1afb276235bae712ad3d292807eb2ac6c716be75b'),
    33: (0x8001B7E4, '215970b6c9147ce198d76c2441f820f740fea588dd0eff298a3dded3adb2deeb'),
}
FLOOR_MODULE = (0x2a3000, 19 * SECTOR_BYTES)
FLOOR_MODULE_BASE = 0x80016000
FLOOR_MODULE_DESCRIPTOR = 0xf9c6c
DUNGEON_STARTUP_DESCRIPTORS = (0x80080ae0, 0x80080ae8, 0x80080e18,
                               0x80080e20, 0x80080ee8, 0x80080e30)
DUNGEON_STARTUP_MENU_ROWS = (256, 384)
DUNGEON_STARTUP_RESET = (0x25c, 408, '79bfa69c64abcc24bb99c900711e9aba9c30ef475bc90d34bebdf466367d1322')
DUNGEON_GRAPHICS_READERS = {
    'file_load_com': FILE_LOAD_COM_WITNESS,
    'run_image_load_commands': (
        0x80041344, 580, 'ec940bfce198e7c1322891ea1c914c3ac6d1ca1b391f53ddb7cd2d1f919dfc78',
    ),
    'image command dispatch table': (
        0x8002d630, 36, '86f8bd911241bb4613ed808485337f05b4e1b3159de6e1a5a0d375e2e06deb87',
    ),
    'decompress_lz': (0x8004068c, 308, 'd05fe8b22ee733327d0e748a54c8f9ffe36db368f23a0bff219d3893e981a5cc'),
    'upload_vram_row_and_cache': (
        0x8003f80c, 236, 'd6207e8fdf4c5f725a6de29e55a20db64bdbbcc8536d2520d6269ae067d7fbf8',
    ),
}
FLOOR_TRACKS = 0x8001f62c - FLOOR_MODULE_BASE
FLOOR_TRACK_BYTES = 50
FLOOR_PACKAGE_TABLE = 0x8006cdc8
FLOOR_PACKAGE_LOOKUP = (0x8003e1c4, 56, 'a3fafd55391d88dcceaa294dd84110f21bdc1ebc59e94a74dedf78bfb1c1c76e')
FLOOR_PACKAGE_CREATOR = (0xcade4, 272, 'a31b0f86c0dc1259bee59437eee52bd1d2d8baa3009d2c5322843bd1b431ee2e')
CALLBACK_MODULE_INDICES = (0xf9eec, 3)
CALLBACK_MODULE_DESCRIPTORS = (0xf9c8c, 16)
CALLBACK_MODULE_BASE = 0x800f6000
CALLBACK_MODULE_READERS = {
    'run_indexed_callback_list': (
        0xe25f4, 152, '2d2c66c1e6bb1a97202a481c0664ab7911c8288aa62bf44f480ba645ac54ec2e',
    ),
    'load_indexed_item_module': (
        0xd7a24, 64, '4901d7f158e7259e3987afbfbb28d2de2f05688f05b2e09f8c0aa0ebbc41589a',
    ),
}
FLOOR_BUILD_READER = (
    0x2a70, 1040, '4ce8c095d9e751c371b2b7698af5122054c321bbc729985fc1cd1511745d16d7',
)
SPELL_RESOURCE_IDS = (0xf8187, 49)
SPELL_MODULE_SECTORS = 12
SPELL_MODULE_FIRST_LBA = 0x607f
SPELL_MODULE_BASE = 0x80024000
SPELL_MODULE_SELECTOR = 3
SPELL_MODULE_ENTRY_WORD = 'dungeon/D_81994800'
# An entry word with a row of its own, or the entry routine whose file also holds the word.
PRIMARY_SPELL_MODULE_ENTRIES = {
    4: 'dungeon/func_81826804',
    10: 'dungeon/D_8184A800',
    25: 'dungeon/func_818A4FD4',
}
# Magic-ball item IDs whose callback is registered at the disc header's target.
MAGIC_BALL_SPELL_ENTRIES = {
    1: 'dungeon/func_818154FC',
    5: 'dungeon/func_8185D488',
    6: 'dungeon/func_818761D8',
    8: 'dungeon/func_81898EBC',
    9: 'dungeon/func_818AAE60',
    11: 'dungeon/func_818D4E68',
    12: 'dungeon/func_818E6800',
    13: 'dungeon/func_818FA12C',
    14: 'dungeon/func_8190B2D0',
    17: 'dungeon/func_81934928',
}
# These callback rows have a separate, evidenced entry word under the same gate.
MAGIC_BALL_SPELL_ENTRY_WORDS = {
    'dungeon/func_818E0800': 'dungeon/D_818E0800',
    'dungeon/func_818E6800': 'dungeon/D_818E6800',
    'dungeon/func_81934928': 'dungeon/D_81934800',
}
# Item and element pairs taught by use_magic_ball whose banks have C entries.
TRAINED_BALL_ENTRIES = {
    (1, 2): 'dungeon/func_8181B3E8',
    (5, 2): 'dungeon/func_818632E4',
    (5, 4): 'dungeon/func_818694D4',
    (6, 1): 'dungeon/func_8186F0C4',
    (6, 4): 'dungeon/func_8187C45C',
    (8, 1): 'dungeon/func_81893474',
    (8, 4): 'dungeon/func_8189ECF0',
    (9, 4): 'dungeon/func_818B1664',
    (11, 1): 'dungeon/func_818C8FD0',
    (11, 2): 'dungeon/func_818CFB74',
    (12, 2): 'dungeon/func_818E0800',
    (13, 1): 'dungeon/func_818EDDB4',
    (13, 2): 'dungeon/func_818F37A4',
    (14, 1): 'dungeon/func_818FF710',
    (14, 2): 'dungeon/func_81905FD0',
}
# Coordinated familiar actions whose equipped-actor route has a C entry.
EQUIPPED_FAMILIAR_SPELL_ENTRIES = {
    3: 'dungeon/func_819A1654',
    13: 'dungeon/func_8194D354',
    14: 'dungeon/func_81978428',
    22: 'dungeon/func_81958878',
    26: 'dungeon/func_8197192C',
}
EQUIPPED_SPELL_SUBSTITUTIONS = {50: 51, 57: 58, 64: 66}
MAGIC_BALL_CATEGORY = 0x80073464
MAGIC_BALL_ACTION_SLOT = 0xf7f64
DUNGEON_ENGINE_DELTA = 0x7ffe5760
MAGIC_BALL_DISPATCHER = (
    0xb31c0, 536, '16a8f9d8f804a3aac6682d1435b7be09459a3eee5a34a1dd42e4c4d25aced50e',
)
MAGIC_BALL_HANDLER = (
    0xdb728, 1236, '9b5af39ef07d9185c7ce971f7250b601b93af9ab9affcc2aea28317b84cce761',
)
TRAINED_BALL_READERS = {
    'fixed familiar slot setup in the first floor module': (
        0x2a3ec0, 344, '36aa2e328404266fbfde3aed08709a33fbcafc0712db36564944dca53c9f4347',
    ),
    'fixed familiar slot setup in the second floor module': (
        0x51f6c0, 344, '36aa2e328404266fbfde3aed08709a33fbcafc0712db36564944dca53c9f4347',
    ),
    'update_item_target_marker': (
        0xd4318, 1532, '53212d3469d38578cc3ab78529433b3a8a9d6b08dab9ad41f77ff30cfd99687d',
    ),
    'use_item_to_increase_ball_charges': (
        0xdc3bc, 452, '29d098726cf6a9e10f7535923ceccffbf7c473d7b0369b8ae910faa190a8c5e6',
    ),
    'apply_genus_change_item': (
        0xdb400, 808, '8fbf7886a70c1baa127ae665a557b6808d2554e73af9553bfcfcf0870a4e64b6',
    ),
    'feed_actor_restore_mp': (
        0xc7f9c, 696, 'ba0f632eca2ec003df4d99f8d86d2c59d0644d6f7cee43141de3fb4181882f4b',
    ),
    'find_ability_slot_by_group': (
        0xc0054, 116, '7e3d9610866e00a4866c004dd385b1bc5490c2c62be652b8dcb5cbb3fde09b83',
    ),
    'begin_actor_spell_action': (
        0xc57a0, 704, '2a1b3991c3a359bd3ffc9b54d50a6ea79dd726a35aea9a18abafb8f9690df962',
    ),
    'update_familiar_summoning': (
        0xb02b0, 960, '5e16459f69a24cbd19090c8bcc113e023f0483ebb9cbfbcb15049c68a8fd4caa',
    ),
    'find_or_retain_sprite_resource_slot': (
        0xbbeb8, 464, '2b4b1b31eb2e5e7488b473e7f3247b68e57c4c9ae09194937a539abda57fcc71',
    ),
    'load_monster_code_module': (
        0xbb434, 580, '02c31c35604cf5760235a28ec6ed0a5bfd4b488137288bb461ac7721e2710af8',
    ),
}
# The fixed familiar slot contains Kewne's factory, action dispatch and caster.
KEWNE_FAMILIAR_BANK = (0x9e3000, 12 * SECTOR_BYTES,
                       '967951fed74d9b2de65ea491fbc26bee3b6cc49b796a526d48b504342998f21e')
KEWNE_SEED_SELECTOR = 0x800dde84 + 2 * 2 - DUNGEON_ENGINE_DELTA
FAMILIAR_COMMAND_STREAMS = (
    (0x4a3014, 14324, '92b77a5ed9d5cbe1fa7920d3c7e1a13c3a34e889d43b1621608d8b05902fc3cd'),
    (0x4a7014, 14338, 'b4bd42291362c1bd643d02e057a09f9740153927bc9995af58622b50ec22b712'),
)
EQUIPPED_FAMILIAR_READERS = {
    'actor anchor setup in the first floor module': (
        0x2a35b8, 1592, 'c9308468121409075abb15fa270445267c4efed6267be9234fc17e870d9ac785',
    ),
    'actor anchor setup in the second floor module': (
        0x51edb8, 1592, 'c9308468121409075abb15fa270445267c4efed6267be9234fc17e870d9ac785',
    ),
    'begin_front_tile_attack': (
        0xa715c, 484, 'ea991a46c4a694c9d64e055510ad23d0d98d05dca79d0789d9b697c53c22000d',
    ),
    'process_dungeon_menu_selection': (
        0xab4b0, 2080, '71a462b1c45085b446d15efaeada08a11794f27bbd41a83dcf9ba15d9c053075',
    ),
    'equip_or_remove_weapon': (
        0xb2b48, 876, 'ccc98f9f080175bf124f9aa7773b43b432639af6e3a41e93029123582d033257',
    ),
}
SPELL_MODULE_READERS = {
    'resolve_spell_effect_resource_id': (
        0xc3c30, 112, '522b5284d8d1aeda1fa31efa55c6cb7f7b54d9072ca175f8bc1837d6ffed442e',
    ),
    'create_actor_spell_effect': (
        0xc3d40, 908, 'e06102fc74ab0af497a0ea29aa2da11f4306cda452a89f787ddb8cb3d2830dfc',
    ),
    'load_spell_effect_code': (
        0xc40cc, 472, '7ff8f80959c35c88ee359e1027907db34401cfaf4ed0592b2697813614c5f444',
    ),
}
RESOURCE_DESCRIPTOR_PACKER = (
    0x12ed4, 32, '2a210bccfaffdff253fa816ffe72ed6c185be5f23a5b21e47b4e94d4a335395d',
)
FLOOR_SPAWN_MODULE_READERS = {
    'choose_floor_layout_and_load_encounters': (
        0x2e80, 1604, '60ffe6db948a52eae0fae5a2cbefc6344f37438386c207ec2fc61aeb8fa0a258',
    ),
    'load_floor_spawn_tables': (
        0x34c4, 388, '58ca2af36f18b1a74da471eb3d958ae7629362519ac604fbb9623bb731413fc8',
    ),
}
CHUNK_BYTES = 16 * SECTOR_BYTES
CHUNK_OUTPUT_LIMITS = {FLOOR_CHUNKS: 0x80200000 - 0x800f0000,
                       TOWN_CHUNKS: 0x80200000 - 0x8012f004}


def scene_sector_count(initial_count, tail):
    """The scene loader reads pairs of bulk chunks, then the descriptor tail."""
    bulk = max(0, initial_count - 0x200)
    return ((bulk + 0x1ff) // 0x200) * 0x200 + tail


def packed_chunk_reads(packed, lba, count):
    sectors = packed >> 23
    if packed & 0x7fffff or not 0 < sectors <= 16 or not count:
        raise ValueError('chunk descriptor differs from the packed-resource reader')
    yield lba, sectors
    # Later reads use complete sixteen-sector chunks at a fixed stride.
    if count > 1:
        yield lba + 16, (count - 1) * 16


def floor_transfers(categories, module, read, transfer):
    """Follow the tables consumed by build_dungeon_floor and load_dungeon_layout."""
    if module is None or len(module) != FLOOR_MODULE[1]:
        raise ValueError('Dungeon floor catalog lies outside its loaded module')
    tracks = list(struct.iter_unpack('<5B', module[FLOOR_TRACKS:FLOOR_TRACKS + FLOOR_TRACK_BYTES]))
    results = {}

    def descriptor(address):
        if FLOOR_MODULE_BASE <= address <= FLOOR_MODULE_BASE + len(module) - 8 and address % 4 == 0:
            return struct.unpack_from('<II', module, address - FLOOR_MODULE_BASE)
        return read(address), read(address + 4)

    def add(category, index, lba, sectors):
        extent = transfer(lba, sectors)
        if extent[0] != 'dungeon':
            raise ValueError('Dungeon floor read names a different disc container')
        results[category, index] = extent

    track_images = {track[3] for track in tracks}
    if FLOOR_IMAGES in categories and any(index >= 3 for index in track_images):
        raise ValueError('Dungeon floor track image index lies outside its resource table')
    selections = {
        FLOOR_IMAGES: (0x8001f588, 27, set(range(3, 27)) | track_images),
        FLOOR_LAYOUTS: (0x8001f604, 10, {track[1] - 1 for track in tracks if track[1]}),
    }
    for category, (table, count, indices) in selections.items():
        if category not in categories:
            continue
        if any(not 0 <= index < count for index in indices):
            raise ValueError('Dungeon floor track index lies outside its resource table')
        seen = set()
        for index in sorted(indices):
            address, = struct.unpack_from('<I', module, table - FLOOR_MODULE_BASE + index * 4)
            packed, lba = descriptor(address)
            if packed & 0x7fffff:
                raise ValueError('Dungeon floor image or layout does not read to scratch')
            if (packed, lba) not in seen:
                add(category, index, lba, packed >> 23)
                seen.add((packed, lba))

    if FLOOR_CHUNKS in categories:
        for kind in sorted({0x29} | {track[0] for track in tracks}):
            if not 0x29 <= kind <= 0x2b:
                raise ValueError('Dungeon floor track kind lies outside its chunk table')
            layout = read(0x8006e7f0 + kind * 4)
            packed, lba = descriptor(read(layout))
            count = read(layout + 4) & 0xffff
            for part, (first, sectors) in enumerate(packed_chunk_reads(packed, lba, count)):
                add(FLOOR_CHUNKS, kind * 2 + part, first, sectors)
    return results


def town_chunk_transfers(town, read, transfer):
    start, size = TOWN_MAP_VARIANTS
    if town is None or start + size - TOWN_ENGINE_DELTA > len(town):
        raise ValueError('Town map variants lie outside their loaded image')
    catalog = TOWN_CHUNK_TABLES[0]
    end = catalog + TOWN_CHUNK_TABLES[1]

    def read_town(address, fmt):
        if address % 4 or not catalog <= address <= end - struct.calcsize(fmt):
            raise ValueError('Town map chunk table pointer lies outside its catalog')
        return struct.unpack_from(fmt, town, address - TOWN_ENGINE_DELTA)

    # init_building_scene_assets skips the special kind at the end of
    # the Town table. init_building_graphics also requests kind zero.
    kinds = set(town[start - TOWN_ENGINE_DELTA:start + size - TOWN_ENGINE_DELTA:32]) | {0}
    result, seen = {}, set()
    for kind in sorted(kinds - {0x29}):
        if not 0 <= kind < 0x29:
            raise ValueError('Town map variant has an invalid chunk kind')
        layout = read(0x8006e7f0 + kind * 4)
        descriptor, count = read_town(layout, '<IH')
        packed, lba = read_town(descriptor, '<II')
        key = packed, lba, count
        if key in seen:
            continue
        seen.add(key)
        for part, (first, sectors) in enumerate(packed_chunk_reads(packed, lba, count)):
            extent = transfer(first, sectors)
            if extent[0] != 'town':
                raise ValueError('Town map chunk read names a different disc container')
            result[TOWN_CHUNKS, kind * 2 + part] = extent
    return result


def executable_reader(executable):
    """Return a bounded reader for the loadable section of a PS-X executable."""
    if not executable.startswith(b'PS-X EXE') or len(executable) < 0x800:
        raise ValueError('invalid executable header for resource reads')
    base, length = struct.unpack_from('<II', executable, 0x18)
    if not 0 < length <= len(executable) - 0x800:
        raise ValueError('invalid executable load extent for resource reads')

    def read_span(address, size):
        if address % 4 or not base <= address <= base + length - size:
            raise ValueError('resource table pointer lies outside the executable')
        offset = address - base + 0x800
        return executable[offset:offset + size]

    return read_span


def transfer_table(executable, volumes, categories, town=None, floor_module=None, *, floor_descriptors=None,
                   callback_descriptors=None, package_selectors=None, catalog_lbas=None, town_module_descriptors=None):
    read_span = executable_reader(executable)

    def read(address, fmt='<I'):
        return struct.unpack(fmt, read_span(address, 4))[0]

    def transfer(lba, sectors):
        size = sectors * SECTOR_BYTES
        hits = []
        for family, (first, length) in volumes.items():
            offset = (lba - first) * SECTOR_BYTES
            if 0 <= offset < offset + size <= length:
                hits.append((family, offset, size))
        if len(hits) != 1:
            raise ValueError('resource read lies outside a single disc container')
        return hits[0]

    result = {}
    if SCENE in categories:
        # load_scene_resource_group handles types 1–3 with the two tables.
        for group in (1, 2, 3):
            count = read(0x8006ce6c + 4 * group, '<i')
            descriptor = read(0x8006ce44 + 8 * group + 4)
            sectors = scene_sector_count(count, read(descriptor) >> 23)
            result[SCENE, group] = transfer(read(descriptor + 4), sectors)
    if MOVIE in categories:
        # load_movie_overlay_once reads the first resource_read_descriptors entry.
        movie = transfer(read(0x80080c54), read(0x80080c50) >> 23)
        if movie[0] != 'ovmovie':
            raise ValueError('movie overlay descriptor names a different disc container')
        result[MOVIE, 0] = movie
    if TRANSITION in categories:
        for name, address, size, digest in (*TRANSITION_READERS, *CD_TRANSFER_READERS):
            check_reader(read_span(address, size), size, digest, name)
        for group, descriptor in enumerate(TRANSITION_DESCRIPTORS):
            packed, lba = struct.unpack('<II', read_span(descriptor, 8))
            extent = transfer(lba, packed >> 23)
            if extent[0] != 'main' or packed & 0x7fffff != 0x20000:
                raise ValueError('MAIN transition descriptor differs from its load window')
            result[TRANSITION, group] = extent
    if INDEXED_SPRITES in categories:
        # The three bundle wrappers call load_indexed_sprite_bundle with
        # indices 0, 1 and 2. Each table entry pairs a CD descriptor with
        # the resource address subsequently used by the upload and relocator.
        for group, container in enumerate(INDEXED_SPRITE_CONTAINERS):
            entry = 0x80071210 + group * 8
            descriptor, destination = read(entry), read(entry + 4)
            packed = read(descriptor)
            extent = transfer(read(descriptor + 4), packed >> 23)
            if extent[0] != container or (0x80000000 | (packed & 0x7fffff)) != destination:
                raise ValueError('indexed sprite descriptor differs from its consumer')
            result[INDEXED_SPRITES, group] = extent
    if TOWN_TEXTURES in categories:
        # load_scene_texture_and_data and load_variant_texture_set queue
        # these descriptor records, then process the image commands at their
        # shared destination. The menu code read is a separate descriptor.
        for index, descriptor in enumerate(range(0x80080bac, 0x80080c1c, 8)):
            packed = read(descriptor)
            extent = transfer(read(descriptor + 4), packed >> 23)
            if extent[0] != 'town' or (packed & 0x7fffff) != 0x20000:
                raise ValueError('Town texture descriptor differs from its consumer')
            result[TOWN_TEXTURES, index] = extent
    if TOWN_CHARACTERS in categories:
        # load_reserved_slot_resources passes the Town catalog's character
        # descriptors to file_load_com. Several of the IDs alias one descriptor.
        start = TOWN_RESOURCE_CATALOG - TOWN_ENGINE_DELTA
        if town is None or len(town) < start + 14 * 4:
            raise ValueError('Town character resource catalog lies outside the Town container')
        seen = set()
        for character in range(1, 14):
            descriptor, = struct.unpack_from('<I', town, start + character * 4)
            if descriptor in seen:
                continue
            seen.add(descriptor)
            packed = read(descriptor)
            extent = transfer(read(descriptor + 4), packed >> 23)
            if extent[0] != 'town' or packed & 0x7fffff:
                raise ValueError('Town character descriptor differs from its consumer')
            result[TOWN_CHARACTERS, character] = extent
    if categories.intersection(FLOOR_CATEGORIES):
        result.update(floor_transfers(categories, floor_module, read, transfer))
    if FLOOR_MODULE_READ in categories:
        if floor_descriptors is None or len(floor_descriptors) != 16:
            raise ValueError('missing Dungeon floor module descriptors')
        # The two floor reload callers each pass one descriptor to Control_CD.
        for group, (packed, lba) in enumerate(struct.iter_unpack('<II', floor_descriptors)):
            extent = transfer(lba, packed >> 23)
            if extent[0] != 'dungeon' or (0x80000000 | (packed & 0x7fffff)) != FLOOR_MODULE_BASE:
                raise ValueError('Dungeon floor module descriptor has the wrong destination')
            result[FLOOR_MODULE_READ, group] = extent
    if DUNGEON_STARTUP_READ in categories:
        for group, address in enumerate(DUNGEON_STARTUP_DESCRIPTORS):
            packed = read(address)
            extent = transfer(read(address + 4), packed >> 23)
            if extent[0] != 'dungeon' or packed & 0x7fffff:
                raise ValueError('Dungeon startup descriptor must read Dungeon sectors to scratch')
            result[DUNGEON_STARTUP_READ, group] = extent
    if FLOOR_PACKAGE_READ in categories:
        if not package_selectors:
            raise ValueError('missing Dungeon floor package selectors')
        seen = set()
        for group in sorted(package_selectors):
            descriptor = read(FLOOR_PACKAGE_TABLE + 4 * group)
            packed = read(descriptor)
            extent = transfer(read(descriptor + 4), packed >> 23)
            if extent[0] != 'dungeon' or packed & 0x7fffff:
                raise ValueError('Dungeon floor package must read Dungeon sectors to scratch')
            if extent not in seen:
                result[FLOOR_PACKAGE_READ, group] = extent
                seen.add(extent)
    if CALLBACK_MODULE_READ in categories:
        if not callback_descriptors:
            raise ValueError('missing Dungeon callback module descriptors')
        for group, (packed, lba) in callback_descriptors.items():
            extent = transfer(lba, packed >> 23)
            if extent[0] != 'dungeon' or (0x80000000 | (packed & 0x7fffff)) != CALLBACK_MODULE_BASE:
                raise ValueError('Dungeon callback module descriptor differs from its load window')
            result[CALLBACK_MODULE_READ, group] = extent
    if TOWN_CHUNKS in categories:
        result.update(town_chunk_transfers(town, read, transfer))
    if TOWN_SETUP in categories:
        for index, (owner, address, family) in enumerate(TOWN_SETUP_DESCRIPTORS):
            if owner == 'town':
                offset = address - TOWN_ENGINE_DELTA
                if town is None or offset + 8 > len(town):
                    raise ValueError('Town setup descriptor lies outside its loaded image')
                packed, lba = struct.unpack_from('<II', town, offset)
            else:
                packed, lba = read(address), read(address + 4)
            extent = transfer(lba, packed >> 23)
            if extent[0] != family or packed & 0x7fffff:
                raise ValueError('Town setup descriptor differs from its consumer')
            result[TOWN_SETUP, index] = extent
    if TOWN_BUILDINGS in categories:
        for index, (address, destination) in enumerate(TOWN_BUILDING_DESCRIPTORS):
            offset = address - TOWN_ENGINE_DELTA
            if town is None or offset + 8 > len(town):
                raise ValueError('Town building descriptor lies outside its loaded image')
            packed, lba = struct.unpack_from('<II', town, offset)
            extent = transfer(lba, packed >> 23)
            if extent[0] != 'town' or (0x80000000 | (packed & 0x7fffff)) != destination:
                raise ValueError('Town building descriptor differs from its consumer')
            result[TOWN_BUILDINGS, index] = extent
    if TOWN_DEFAULT_SCENE in categories:
        # change_map selects this resident descriptor outside scene selector 12.
        packed, lba = struct.unpack('<II', read_span(TOWN_DEFAULT_SCENE_DESCRIPTOR, 8))
        extent = transfer(lba, packed >> 23)
        if extent[0] != 'town' or (0x80000000 | (packed & 0x7fffff)) != TOWN_SCENE_BASE:
            raise ValueError('Town default scene descriptor differs from its consumer')
        result[TOWN_DEFAULT_SCENE, 0] = extent
    for category in categories.intersection(TOWN_READ_DESTINATIONS):
        descriptors = (town_module_descriptors or {}).get(category)
        if not descriptors:
            raise ValueError(f'missing descriptors for {category}')
        seen = set()
        for group, (packed, lba) in descriptors.items():
            extent = transfer(lba, packed >> 23)
            if extent[0] != 'town' or (0x80000000 | (packed & 0x7fffff)) != TOWN_READ_DESTINATIONS[category]:
                raise ValueError(f'{category} descriptor differs from its load window')
            if extent in seen:
                raise ValueError(f'{category} descriptors repeat a sector extent')
            seen.add(extent)
            result[category, group] = extent
    if TOWN_RUNTIME_RESOURCES in categories:
        # The runtime directory passes these resident keys to file_load_com.
        for index in range(TOWN_RUNTIME_COUNT):
            descriptor = TOWN_RUNTIME_TABLE + 8 * index
            packed, lba = read(descriptor), read(descriptor + 4)
            extent = transfer(lba, packed >> 23)
            if extent[0] != 'town' or packed & 0x7fffff:
                raise ValueError('Town runtime resource descriptor must read Town sectors to scratch')
            result[TOWN_RUNTIME_RESOURCES, index] = extent
    if TOWN_CATALOG_MODULE in categories:
        packed, lba = struct.unpack('<II', read_span(TOWN_CATALOG_DESCRIPTOR, 8))
        extent = transfer(lba, packed >> 23)
        if extent[0] != 'town' or packed >> 23 != TOWN_CATALOG_SECTORS or (
            0x80000000 | (packed & 0x7fffff)
        ) != TOWN_CATALOG_BASE:
            raise ValueError('Town catalog module descriptor differs from its load window')
        result[TOWN_CATALOG_MODULE, 0] = extent
    if TOWN_CATALOG_TEXTURE in categories:
        if catalog_lbas is None or len(catalog_lbas) != TOWN_CATALOG_COUNT:
            raise ValueError('missing Town catalog texture selectors')
        for group, lba in enumerate(catalog_lbas):
            extent = transfer(lba, TOWN_CATALOG_TEXTURE_SECTORS)
            if extent[0] != 'town':
                raise ValueError('Town catalog texture must read Town sectors')
            result[TOWN_CATALOG_TEXTURE, group] = extent
    if FLOOR_SPAWNS in categories:
        # Ordinary floors start at one. choose_floor_layout_and_load_encounters skips
        # load_floor_spawn_tables from floor forty onward.
        for floor in range(1, 40):
            extent = transfer(0x3f5e + floor, 1)
            if extent[0] != 'dungeon':
                raise ValueError('Dungeon spawn table read names a different disc container')
            result[FLOOR_SPAWNS, floor] = extent
    if EFFECT_BANK in categories:
        # audio_load_sound_effect_bank submits both reads of each bank.
        # Each record pairs a read to scratch with a read to a fixed destination.
        for index, address in enumerate(range(0x8006e61c, 0x8006e6f4, 12)):
            if not 1 <= (read(address) & 0xffff) <= 3:
                raise ValueError('sound effect bank has an invalid channel slot')
            for part, scratch in enumerate((True, False), 1):
                descriptor = read(address + part * 4)
                packed = read(descriptor)
                if (packed & 0x7fffff == 0) != scratch:
                    raise ValueError('sound effect bank descriptor has the wrong destination mode')
                result[EFFECT_BANK, 2 * index + part - 1] = transfer(read(descriptor + 4), packed >> 23)
    if SOUND_SET in categories:
        # load_sound_set reads one pair per sound mode.
        for index, address in enumerate(range(0x8006e6f4, 0x8006e704, 4)):
            descriptor = read(address)
            packed = read(descriptor)
            if (packed & 0x7fffff == 0) != (index % 2 == 0):
                raise ValueError('sound set descriptor has the wrong destination mode')
            result[SOUND_SET, index] = transfer(read(descriptor + 4), packed >> 23)
    if SOUND_STREAM in categories:
        # load_sound_stream_and_sound_set replaces only the destination before submitting a read.
        for index, address in enumerate(range(0x8006e704, 0x8006e7b4, 4)):
            descriptor = read(address)
            result[SOUND_STREAM, index] = transfer(read(descriptor + 4), read(descriptor) >> 23)
    return result


def verify_records(records, executable, volumes, town=None, floor_module=None, *, floor_descriptors=None,
                   callback_descriptors=None, package_selectors=None, catalog_lbas=None, town_module_descriptors=None):
    categories = {row['category'] for row in records}
    expected = transfer_table(executable, volumes, categories, town, floor_module,
                              floor_descriptors=floor_descriptors, callback_descriptors=callback_descriptors,
                              package_selectors=package_selectors, catalog_lbas=catalog_lbas,
                              town_module_descriptors=town_module_descriptors)
    actual = {(row['category'], row['group']): (row['container'], row['foff'], row['size'])
              for row in records}
    if len(actual) != len(records) or actual != expected:
        raise ValueError('coverage records disagree with the executable resource read tables')
    return actual


def check_reader(data, length, expected, name):
    if len(data) != length or sha256(data).hexdigest() != expected:
        raise ValueError(f'Reader {name} differs from the disc witness')


def check_town_building_readers(executable, checked_slice):
    """Verify the transition's two building issuers and their CD path."""
    read = executable_reader(executable)
    file_loader = ('file_load_com', *FILE_LOAD_COM_WITNESS)
    for name, address, size, digest in (TOWN_TRANSITION_READER, file_loader, *CD_TRANSFER_READERS):
        check_reader(read(address, size), size, digest, name)
    for name, address, size, digest in TOWN_BUILDING_READERS:
        data = checked_slice('town', address - TOWN_ENGINE_DELTA, size)
        check_reader(data, size, digest, name)


def town_square_door_descriptors(square):
    """Follow direct door spawn entries to their scene and CD descriptors."""
    def read(address, fmt):
        offset = address - TOWN_SCENE_BASE
        if address % 4 or not 0 <= offset <= len(square) - struct.calcsize(fmt):
            raise ValueError('Town Square record lies outside the loaded module')
        return struct.unpack_from(fmt, square, offset)

    map_targets = {}
    group = TOWN_SQUARE_GROUPS
    while read(group, '<I')[0]:
        _, _, selector, _, entries, _, _ = read(group, '<7I')
        group += 28
        if selector:
            continue
        while True:
            active, flags, bitmap, _, state, item, variant, target, callback, _, _ = read(entries, '<BBHBBBBIIHH')
            entries += 20
            if flags == 0x80:
                break
            if (active or callback != TOWN_DOOR_CALLBACK_ID or variant or state == 1 or item
                    or flags & 0xC8 != 0x40):
                continue
            start, end = TOWN_SQUARE_MAPS
            if not start <= target < end or (target - start) % 20:
                continue
            area, room, _, _, descriptor = read(target, '<4HI')
            if area == 12 and room in TOWN_SQUARE_ROOMS:
                if (bitmap, flags & 1) != TOWN_SQUARE_BITMAP_REQUIREMENTS.get(room, (1, 0)):
                    continue
                if map_targets.setdefault(room, (target, descriptor)) != (target, descriptor):
                    raise ValueError(f'Town Square room {room} has conflicting door destinations')
    if map_targets.keys() != TOWN_SQUARE_ROOMS:
        raise ValueError('Town Square is missing a qualifying door record')
    return {room: read(descriptor, '<II') for room, (_, descriptor) in map_targets.items()}


def town_interior_door_descriptor(module, spawn, room):
    """Follow a direct interior door to the destination map and CD descriptor."""
    def read(address, fmt):
        offset = address - TOWN_SCENE_BASE
        if address % 4 or not 0 <= offset <= len(module) - struct.calcsize(fmt):
            raise ValueError('Town interior door pointer lies outside the loaded module')
        return struct.unpack_from(fmt, module, offset)

    active, flags, bit, _, state, item, variant, target, callback, _, _ = read(spawn, '<BBHBBBBIIHH')
    if (active, flags, bit, state, item, variant, callback) != (0, 0x40, 1, 0, 0, 0, TOWN_DOOR_CALLBACK_ID):
        raise ValueError(f'Town interior room {room} spawn differs from the observed door')
    area, map_room, descriptor = read(target, '<HH4xI')
    if (area, map_room) != (12, room):
        raise ValueError(f'Town interior room {room} map differs from the observed destination')
    return read(descriptor, '<II')


def check_town_door_readers(executable, volumes, read_town, checked_slice):
    read = executable_reader(executable)
    check_reader(read(0x80033B2C, 76), 76,
                 'b640aac9f45f094a1408887bc33cb2f9aa24ba7e99c506d24a429c6601406c5e',
                 'test_resident_bitmap_bit')
    for name, address, size, expected in TOWN_DOOR_ENGINE_READERS:
        check_reader(read_town(address, size), size, expected, name)
    initializer, = struct.unpack('<I', read_town(TOWN_DOOR_INITIALIZER_SLOT, 4))
    if initializer != TOWN_DOOR_INITIALIZER:
        raise ValueError('Town object callback slot does not select the door initializer')
    placement = transfer_table(executable, volumes, {TOWN_DEFAULT_SCENE})[TOWN_DEFAULT_SCENE, 0]
    square = checked_slice(*placement)
    check_reader(square, TOWN_SQUARE_SECTORS * SECTOR_BYTES, TOWN_SQUARE_SHA256,
                 'Town Square object-set initializer and tables')
    doors = town_square_door_descriptors(square)
    parents = {TOWN_DOOR_SCENE: {source: doors[source] for source, _ in TOWN_INTERIOR_DOORS.values()}}
    transfers = transfer_table(executable, volumes, {TOWN_DOOR_SCENE}, town_module_descriptors=parents)
    for room, (source, spawn) in TOWN_INTERIOR_DOORS.items():
        module = checked_slice(*transfers[TOWN_DOOR_SCENE, source])
        doors[room] = town_interior_door_descriptor(module, spawn, room)
    return doors


def town_transition_descriptors(read, read_town):
    """Resolve the startup map and the alternate home selected on the Dungeon exit path."""
    check_reader(read_town(0x800B2834, 108), 108,
                 '0a5bbf36aacd976b7383d6d9ba03c583159d9cbfa5a0577efb77680b601f9da8',
                 'get_player_homerank')
    values = read_town(TOWN_HOME_VALUES, 4)
    if values.find(b'\0') != 3 or len(set(values)) != 4:
        raise ValueError('Town home rank table must end after three distinct ranks')
    area, room, startup = struct.unpack('<HH4xI', read(TOWN_TRANSITION_MAP, 12))
    if (area, room) != (12, 52):
        raise ValueError('Town startup map differs from the opening scene')
    home_maps = struct.unpack('<3I', read(TOWN_HOME_MAPS, 12))
    home_descriptors = set()
    for rank, address in enumerate(home_maps):
        area, room, descriptor = struct.unpack('<HH4xI', read(address, 12))
        if (area, room) != (12, rank + 1):
            raise ValueError('Town alternate home table differs from its rank selector')
        home_descriptors.add(descriptor)
    if len(home_descriptors) != 1:
        raise ValueError('Town alternate home ranks do not share a CD descriptor')
    alternate, = home_descriptors
    return {0: struct.unpack('<II', read_town(startup, 8)),
            1: struct.unpack('<II', read_town(alternate, 8))}


def town_script_scene_descriptors(read_town):
    """Resolve the map-change selectors for the room 53 and 54 scene reads."""
    slot, function = TOWN_MAP_CHANGE_SERVICE
    if struct.unpack('<I', read_town(TOWN_SERVICES + 4 * slot, 4)) != (function,):
        raise ValueError('Town map-change service slot differs from its reader')
    table = read_town(TOWN_SCRIPT_MAPS, 4 * len(TOWN_SCRIPT_MAP_ROOMS))
    descriptors = {}
    for (address,), room in zip(struct.iter_unpack('<I', table), TOWN_SCRIPT_MAP_ROOMS, strict=True):
        area, map_room, descriptor = struct.unpack('<HH4xI', read_town(address, 12))
        if (area, map_room) != (12, room):
            raise ValueError('Town script map table differs from its selector')
        if descriptors.setdefault(room, descriptor) != descriptor:
            raise ValueError('Town script selectors for one room disagree on its descriptor')
    return {room: struct.unpack('<II', read_town(address, 8)) for room, address in descriptors.items()}


def town_script_cache_descriptor(module, room, volumes, checked_slice):
    """Check the resource size computed by the scene before read_cd_data_and_wait rounds it."""
    record, buffer, module_digest, script_digest = TOWN_SCRIPT_CACHE_WITNESSES[room]
    check_reader(module, len(module), module_digest, f'Town room {room} scene module')

    def read(address, fmt):
        offset = address - TOWN_SCENE_BASE
        if address % 4 or not 0 <= offset <= len(module) - struct.calcsize(fmt):
            raise ValueError('Town script cache record lies outside its scene module')
        return struct.unpack_from(fmt, module, offset)

    descriptor, end = read(record + 8, '<II')
    packed, lba = read(descriptor, '<II')
    # find_masked_record_and_initialize subtracts the cache base minus one word
    # from the end pointer and adds one word before installing the byte count.
    length = end - buffer + 8
    sectors = (length + SECTOR_BYTES - 1) // SECTOR_BYTES
    first, volume_size = volumes['town']
    offset = (lba - first) * SECTOR_BYTES
    if (length < 16 or packed & 0x7fffff or sectors != packed >> 23
            or not 0 <= offset < offset + sectors * SECTOR_BYTES <= volume_size):
        raise ValueError('Town script cache size differs from the scene descriptor')
    script = checked_slice('town', offset, length)
    check_reader(script, length, script_digest, f'Town room {room} cached script')
    return packed, lba


def town_minigame_descriptors(read_town):
    check_reader(read_town(0x800C22A4, 548), 548,
                 '104df1e98d02d04bd187c303b3919cab82b727a2471f55d203c2482f9f0c7b24',
                 'Town minigame starters and loaders')
    for slot, address in TOWN_MINIGAME_SERVICES.items():
        if struct.unpack('<I', read_town(TOWN_SERVICES + slot * 4, 4)) != (address,):
            raise ValueError(f'Town minigame service slot {slot} differs from its starter')
    return {group: struct.unpack('<II', read_town(address, 8))
            for group, address in enumerate(TOWN_MINIGAME_DESCRIPTORS)}


def town_map_file_descriptors(read, read_town):
    """Bind the observed Town map file lists to their builder and consumer."""
    setup, = struct.unpack('<I', read(TOWN_DISPATCH_RECORDS + 12 * TOWN_MAP_FILE_BUILDER_ENTRY + 4, 4))
    callbacks, = struct.unpack('<I', read(setup, 4))
    name, builder, size, digest = TOWN_MAP_FILE_BUILDER
    if struct.unpack('<I', read(callbacks, 4)) != (builder,):
        raise ValueError('Town map file setup callback differs from its builder')
    check_reader(read_town(builder, size), size, digest, name)
    loader, = struct.unpack('<I', read(TOWN_DISPATCH_RECORDS + 12 * TOWN_MAP_FILE_LOADER_ENTRY + 4, 4))
    if struct.unpack('<I', read(loader + 12, 4)) != (TOWN_MAP_FILE_LIST,):
        raise ValueError('Town map file loader names a different list')
    variant, kind = TOWN_MAP_FILE_VARIANT
    if read_town(TOWN_MAP_VARIANTS[0] + 32 * variant, 4)[0] != kind:
        raise ValueError('Town map file variant differs from its captured branch')
    for room, (kind, expected_pair) in TOWN_MAP_FILE_ROOM_PAIRS.items():
        pair = struct.unpack('<II', read_town(TOWN_MAP_FILE_PAIRS + 8 * kind, 8))
        if read_town(TOWN_MAP_VARIANTS[0] + 32 * room, 4)[0] != kind or pair != expected_pair:
            raise ValueError(f'Town room {room} map file pair differs from its captured list')
    return {group: struct.unpack('<II', read_town(address, 8))
            for group, address in enumerate(TOWN_MAP_FILE_DESCRIPTORS)}


def runtime_cache_source(module, records, key, name):
    """Resolve agreeing source records for a captured cache lookup key."""
    placements = set()
    for address in records:
        offset = address - TOWN_SCENE_BASE
        if address % 4 or not 0 <= offset <= len(module) - 16:
            raise ValueError(f'{name} source record lies outside the module')
        packed_key, descriptor, end = struct.unpack_from('<I4xII', module, offset)
        if ((packed_key >> 23) & 1, (packed_key >> 24) & 63, (packed_key >> 16) & 127) != key:
            raise ValueError(f'{name} source changed its preload key')
        placements.add((descriptor, end))
    if len(placements) != 1:
        raise ValueError(f'{name} preload sources disagree')
    return placements.pop()


def runtime_cache_transfer(module, source, buffer, volumes, checked_slice, digest, name):
    descriptor, end = source
    offset = descriptor - TOWN_SCENE_BASE
    if descriptor % 4 or not 0 <= offset <= len(module) - 8:
        raise ValueError(f'{name} descriptor lies outside the module')
    initial_size, lba = struct.unpack_from('<II', module, offset)
    # The initializer writes the length into the first descriptor word.
    length = end - buffer + 8
    sectors = (length + SECTOR_BYTES - 1) // SECTOR_BYTES
    first, volume_size = volumes['town']
    file_offset = (lba - first) * SECTOR_BYTES
    if (initial_size or length < 16 or sectors > 0x1ff
            or not 0 <= file_offset < file_offset + sectors * SECTOR_BYTES <= volume_size):
        raise ValueError(f'{name} installed size or read window is invalid')
    payload = checked_slice('town', file_offset, length)
    check_reader(payload, length, digest, f'{name} payload')
    return sectors << 23, lba


def town_home_cache_source(module, volumes, checked_slice):
    """Resolve the preload key and the byte count installed by the home scene."""
    size, digest = TOWN_HOME_CACHE_MODULE_WITNESS
    check_reader(module, size, digest, 'Town primary home module')
    name = 'Town home cache'
    source = runtime_cache_source(module, TOWN_HOME_CACHE_SOURCE_RECORDS, TOWN_HOME_CACHE_REQUEST_KEY, name)
    return runtime_cache_transfer(module, source, TOWN_HOME_CACHE_BUFFER, volumes, checked_slice,
                                  TOWN_HOME_CACHE_PAYLOAD_SHA256, name)


def town_staged_cache_descriptor(module, room, volumes, checked_slice):
    record, buffer, module_digest, payload_digest = TOWN_STAGED_CACHE_WITNESSES[room]
    name = f'Town room {room} staged cache'
    check_reader(module, len(module), module_digest, f'{name} module')
    source = runtime_cache_source(module, (record,), (1, room, 0), name)
    return runtime_cache_transfer(module, source, buffer, volumes, checked_slice, payload_digest, name)


def town_square_cache_descriptors(square, volumes, checked_slice):
    descriptors = {}
    for key, (record, digest) in TOWN_SQUARE_CACHE_WITNESSES.items():
        name = f'Town Square cache key {key}'
        source = runtime_cache_source(square, (record,), (0, key, 0), name)
        descriptors[TOWN_SQUARE_CACHE_GROUP_BASE + key] = runtime_cache_transfer(
            square, source, TOWN_SQUARE_CACHE_BUFFER, volumes, checked_slice, digest, name)
    return descriptors


def town_home_cache_descriptor(read, read_town, volumes, checked_slice):
    room = TOWN_HOME_CACHE_ROOM
    record, = struct.unpack('<I', read(TOWN_PRIMARY_HOME_MAPS + 4 * (room - 1), 4))
    area, selected_room, descriptor = struct.unpack('<HH4xI', read(record, 12))
    if (area, selected_room) != (12, room):
        raise ValueError('Town primary home map differs from the captured room')
    packed, lba = struct.unpack('<II', read_town(descriptor, 8))
    size = (packed >> 23) * SECTOR_BYTES
    first, volume_size = volumes['town']
    offset = (lba - first) * SECTOR_BYTES
    if (size != TOWN_HOME_CACHE_MODULE_WITNESS[0]
            or (0x80000000 | (packed & 0x7fffff)) != TOWN_SCENE_BASE
            or not 0 <= offset < offset + size <= volume_size):
        raise ValueError('Town primary home descriptor differs from its load window')
    module = checked_slice('town', offset, size)
    return town_home_cache_source(module, volumes, checked_slice)


def read_town_module_descriptors(executable, volumes, categories, checked_slice):
    read = executable_reader(executable)

    def read_town(address, size):
        offset = address - TOWN_ENGINE_DELTA
        if address % 4 or not 0 <= offset <= TOWN_ENGINE_BYTES - size:
            raise ValueError('Town module reader lies outside the loaded Town engine')
        return checked_slice('town', offset, size)

    readers = CD_TRANSFER_READERS
    if categories.intersection((TOWN_DOOR_SCENE, TOWN_TRANSITION_SCENE, TOWN_SCRIPT_SCENE, TOWN_SCRIPT_CACHE,
                                TOWN_HOME_CACHE, TOWN_STAGED_CACHE)):
        readers += TOWN_SCENE_EXEC_READERS
    if categories.intersection((TOWN_TRANSITION_SCENE, TOWN_SCRIPT_SCENE, TOWN_SCRIPT_CACHE)):
        readers += TOWN_TRANSITION_READERS
    if categories.intersection((TOWN_SCRIPT_SCENE, TOWN_SCRIPT_CACHE)):
        readers += TOWN_SCRIPT_EXEC_READERS
    if TOWN_MAP_FILES in categories:
        readers += TOWN_MAP_FILE_EXEC_READERS
    if TOWN_HOME_CACHE in categories:
        readers += TOWN_HOME_CACHE_EXEC_READERS
    elif TOWN_STAGED_CACHE in categories:
        readers += (('read_cd_data_and_wait', *START_CD_READ_WITNESS),)
    for name, address, size, expected in readers:
        check_reader(read(address, size), size, expected, name)

    descriptors = {}
    if categories.intersection((TOWN_DOOR_SCENE, TOWN_STAGED_CACHE)):
        descriptors[TOWN_DOOR_SCENE] = check_town_door_readers(executable, volumes, read_town, checked_slice)
    if TOWN_STAGED_CACHE in categories:
        transfers = transfer_table(executable, volumes, {TOWN_DOOR_SCENE}, town_module_descriptors=descriptors)
        square = transfer_table(executable, volumes, {TOWN_DEFAULT_SCENE})[TOWN_DEFAULT_SCENE, 0]
        cache_reads = town_square_cache_descriptors(checked_slice(*square), volumes, checked_slice)
        cache_reads.update({
            room: town_staged_cache_descriptor(checked_slice(*transfers[TOWN_DOOR_SCENE, room]),
                                                room, volumes, checked_slice)
            for room in TOWN_STAGED_CACHE_WITNESSES
        })
        descriptors[TOWN_STAGED_CACHE] = cache_reads
    if TOWN_TRANSITION_SCENE in categories:
        descriptors[TOWN_TRANSITION_SCENE] = town_transition_descriptors(read, read_town)
    if categories.intersection((TOWN_SCRIPT_SCENE, TOWN_SCRIPT_CACHE)):
        for name, address, size, expected in TOWN_SCRIPT_ENGINE_READERS:
            check_reader(read_town(address, size), size, expected, name)
        script_scenes = town_script_scene_descriptors(read_town)
        startup_maps = descriptors.get(TOWN_TRANSITION_SCENE)
        if startup_maps is None:
            startup_maps = town_transition_descriptors(read, read_town)
        modules = {52: startup_maps[0], **script_scenes}
        transfers = transfer_table(executable, volumes, {TOWN_SCRIPT_SCENE},
                                   town_module_descriptors={TOWN_SCRIPT_SCENE: modules})
        descriptors[TOWN_SCRIPT_SCENE] = script_scenes
        descriptors[TOWN_SCRIPT_CACHE] = {
            room: town_script_cache_descriptor(checked_slice(*transfers[TOWN_SCRIPT_SCENE, room]),
                                               room, volumes, checked_slice)
            for room in TOWN_SCRIPT_CACHE_WITNESSES
        }
    if TOWN_MINIGAME_MODULE in categories:
        descriptors[TOWN_MINIGAME_MODULE] = town_minigame_descriptors(read_town)
    if TOWN_MAP_FILES in categories:
        descriptors[TOWN_MAP_FILES] = town_map_file_descriptors(read, read_town)
    if categories.intersection((TOWN_HOME_CACHE, TOWN_STAGED_CACHE)):
        for name, address, size, expected in TOWN_CACHE_ENGINE_READERS:
            check_reader(read_town(address, size), size, expected, name)
    if TOWN_HOME_CACHE in categories:
        descriptors[TOWN_HOME_CACHE] = {TOWN_HOME_CACHE_ROOM: town_home_cache_descriptor(
            read, read_town, volumes, checked_slice)}
    return descriptors


def check_town_catalog_scene_reader(executable):
    read = executable_reader(executable)
    for name, (address, length, expected) in TOWN_CATALOG_EXEC_READERS.items():
        check_reader(read(address, length), length, expected, name)


def read_town_catalog_lbas(module):
    """Follow the detail handlers' selector table within the loaded catalog."""
    def read(address, size):
        offset = address - TOWN_CATALOG_BASE
        if not 0 <= offset <= len(module) - size:
            raise ValueError('Town catalog table lies outside its loaded module')
        return module[offset:offset + size]

    for name, (address, length, expected) in TOWN_CATALOG_MODULE_READERS.items():
        check_reader(read(address, length), length, expected, name)
    for phase, name in TOWN_CATALOG_PHASES.items():
        target, = struct.unpack('<I', read(TOWN_CATALOG_HANDLERS + 4 * phase, 4))
        if target != TOWN_CATALOG_MODULE_READERS[name][0]:
            raise ValueError('Town catalog phase handler differs from its dispatch table')

    table = read(TOWN_CATALOG_POINTERS, TOWN_CATALOG_COUNT * 4)
    lbas = []
    for (address,) in struct.iter_unpack('<I', table):
        offset = address - TOWN_CATALOG_RESOURCES
        if not 0 <= offset < TOWN_CATALOG_COUNT * 8 or offset % 8:
            raise ValueError('Town catalog texture pointer lies outside its resource records')
        # Both loaders take only the LBA and build a fresh eight-sector request.
        lba, = struct.unpack('<I', read(address + 4, 4))
        lbas.append(lba)
    return lbas


def check_town_catalog_texture_payload(data):
    if len(data) != TOWN_CATALOG_TEXTURE_SECTORS * SECTOR_BYTES:
        raise ValueError('Town catalog texture has the wrong transfer size')
    pixels, used = decode(data[TOWN_CATALOG_PALETTE_BYTES:], TOWN_CATALOG_PIXEL_BYTES)
    if len(pixels) != TOWN_CATALOG_PIXEL_BYTES:
        raise ValueError('Town catalog texture has the wrong decoded size')
    return TOWN_CATALOG_PALETTE_BYTES + used


def check_resource_descriptor_packer(executable):
    start, length, expected = RESOURCE_DESCRIPTOR_PACKER
    check_reader(executable[start:start + length], length, expected, 'pack_tagged_resource_descriptor')


def check_dungeon_graphics_readers(executable):
    read_span = executable_reader(executable)
    for name, (address, size, digest) in DUNGEON_GRAPHICS_READERS.items():
        check_reader(read_span(address, size), size, digest, name)


def check_dungeon_startup_readers(floor_reads, read):
    """Verify the guarded reset routine in both floor placements."""
    offset, size, digest = DUNGEON_STARTUP_RESET
    for group in range(2):
        family, start, length = floor_reads[FLOOR_MODULE_READ, group]
        if offset + size > length:
            raise ValueError('Dungeon startup reset lies outside its floor module')
        check_reader(read(family, start + offset, size), size, digest,
                     f'reset_dungeon_runtime_state in floor module {group}')


def read_floor_package_selectors(executable, floor_reads, read):
    """Verify both floor builders and recover their fixed and generated selectors."""
    address, size, digest = FLOOR_PACKAGE_LOOKUP
    check_reader(executable_reader(executable)(address, size), size, digest, 'load_indexed_resource_package')
    start, size, digest = FLOOR_PACKAGE_CREATOR
    check_reader(read('dungeon', start, size), size, digest, 'create_circular_segment_object')
    # Both generated branches reduce a nonnegative input modulo 24, then add 3.
    selected = set(range(3, 27))
    for group in range(2):
        family, offset, length = floor_reads[FLOOR_MODULE_READ, group]
        if length != FLOOR_MODULE[1]:
            raise ValueError(f'Dungeon floor package reader is missing floor module {group}')
        start, size, digest = FLOOR_BUILD_READER
        check_reader(read(family, offset + start, size), size, digest, f'build_dungeon_floor in floor module {group}')
        tracks = read(family, offset + FLOOR_TRACKS, FLOOR_TRACK_BYTES)
        for track in tracks[2::5]:
            if not 0 <= track < 27:
                raise ValueError('Dungeon floor package track lies outside its resource table')
            selected.add(track)
    return selected


def check_floor_spawn_readers(executable, transfers, read):
    """Authenticate the spawn reader chain in both loaded floor modules."""
    check_resource_descriptor_packer(executable)
    for group in (0, 1):
        extent = transfers.get((FLOOR_MODULE_READ, group))
        if extent is None:
            raise ValueError(f'Dungeon spawn table reader is missing floor module {group}')
        module = read(*extent)
        for name, (start, length, expected) in FLOOR_SPAWN_MODULE_READERS.items():
            check_reader(module[start:start + length], length, expected, f'{name} in floor module {group}')


def read_callback_module_descriptors(floor_reads, read):
    """Follow both floor track tables through the indexed Dungeon module loader."""
    for name, (start, length, expected) in CALLBACK_MODULE_READERS.items():
        check_reader(read('dungeon', start, length), length, expected, name)
    indices = read('dungeon', *CALLBACK_MODULE_INDICES)
    descriptors = list(struct.iter_unpack('<II', read('dungeon', *CALLBACK_MODULE_DESCRIPTORS)))
    selected = set()
    for group in (0, 1):
        extent = floor_reads.get((FLOOR_MODULE_READ, group))
        if extent is None or extent[2] != FLOOR_MODULE[1]:
            raise ValueError(f'Dungeon callback reader is missing floor module {group}')
        container, offset, _ = extent
        start, length, expected = FLOOR_BUILD_READER
        check_reader(read(container, offset + start, length), length, expected,
                     f'floor callback dispatch in floor module {group}')
        tracks = read(container, offset + FLOOR_TRACKS, FLOOR_TRACK_BYTES)
        for selector in set(tracks[4::5]) - {0}:
            if selector > len(indices) or indices[selector - 1] >= len(descriptors):
                raise ValueError('Dungeon floor callback selector lies outside its module tables')
            selected.add(indices[selector - 1])
    return {index: descriptors[index] for index in sorted(selected)}


def dungeon_item_records(read_span, category_address):
    category = read_span(category_address, 20)
    records, = struct.unpack_from('<I', category, 12)
    if category[0] != 0 or category[2] < 2 or not records:
        raise ValueError('Dungeon item category differs from the records used by its handler')
    return read_span(records, category[2] * 20)


def dungeon_item_tables(read_span, read, category_address, action_slot):
    items = dungeon_item_records(read_span, category_address)
    count = len(items) // 20
    actions, = struct.unpack('<I', read('dungeon', action_slot, 4))
    if actions % 4 or actions < DUNGEON_ENGINE_DELTA:
        raise ValueError('Dungeon item action table lies outside the Dungeon engine')
    handlers = read('dungeon', actions - DUNGEON_ENGINE_DELTA, (count - 1) * 4)
    return items, handlers


def item_action_flags(item, items, handlers, handler_witness):
    if not 0 < item < len(items) // 20:
        raise ValueError(f'Dungeon item {item} lies outside its category')
    flags, _, name = struct.unpack_from('<HhI', items, 20 * item)
    action, = struct.unpack_from('<I', handlers, 4 * (item - 1))
    expected = (DUNGEON_ENGINE_DELTA + handler_witness[0]) & 0xffffff
    if not name or flags & 0x10 or action & 0xffffff != expected:
        raise ValueError(f'Dungeon item {item} differs from its action record')
    return flags


def check_ball_training_route(read_span, read):
    """Authenticate giving, charging and commanding the familiar."""
    for name, (start, size, digest) in TRAINED_BALL_READERS.items():
        check_reader(read('dungeon', start, size), size, digest, name)
    start, size, digest = KEWNE_FAMILIAR_BANK
    check_reader(read('dungeon', start, size), size, digest, 'Kewne fixed familiar bank')
    for start, size, digest in FAMILIAR_COMMAND_STREAMS:
        check_reader(read('dungeon', start, size), size, digest, 'familiar command menu stream')
    selector, = struct.unpack('<H', read('dungeon', KEWNE_SEED_SELECTOR, 2))
    if not selector & (3 << 6):
        raise ValueError('Kewne seed action selector does not accept the genus change')

    # The two seeds with specific branches and the wind seed all reach the
    # same genus reader. Category ten's third item increments ball charges.
    seeds = dungeon_item_tables(read_span, read, MAGIC_BALL_CATEGORY - 20, MAGIC_BALL_ACTION_SLOT - 4)
    for seed in (5, 6, 7):
        item_action_flags(seed, *seeds, TRAINED_BALL_READERS['apply_genus_change_item'])
    chargers = dungeon_item_tables(read_span, read, MAGIC_BALL_CATEGORY + 6 * 20, MAGIC_BALL_ACTION_SLOT + 6 * 4)
    item_action_flags(3, *chargers, TRAINED_BALL_READERS['use_item_to_increase_ball_charges'])


def check_equipped_familiar_route(read_span, read):
    for name, (start, size, digest) in EQUIPPED_FAMILIAR_READERS.items():
        check_reader(read('dungeon', start, size), size, digest, name)

    # The resident sword category contains a normal sword that the item menu
    # equips on the actor whose weapon kind the spell resolver reads.
    swords = dungeon_item_records(read_span, MAGIC_BALL_CATEGORY + (15 - 4) * 20)
    flags, _, name = struct.unpack_from('<HhI', swords, 20)
    if not name or flags & 0x10:
        raise ValueError('Dungeon sword catalog lacks the equipped familiar spell witness')


def magic_ball_spell_entries(executable, read, *, alternate_ids=None):
    """Follow directly used and learned magic balls through the spell selectors."""
    for name, (start, length, expected) in (
            ('dispatch_dungeon_category_action', MAGIC_BALL_DISPATCHER),
            ('use_magic_ball', MAGIC_BALL_HANDLER)):
        check_reader(read('dungeon', start, length), length, expected, name)

    read_span = executable_reader(executable)
    items, handlers = dungeon_item_tables(read_span, read, MAGIC_BALL_CATEGORY, MAGIC_BALL_ACTION_SLOT)
    entries = {}
    for item, entry in MAGIC_BALL_SPELL_ENTRIES.items():
        flags = item_action_flags(item, items, handlers, MAGIC_BALL_HANDLER)
        variant = 1 if flags & 2 else 2 if flags & 4 else 0
        entries[3 * (item - 1) + variant] = entry

    if TRAINED_BALL_ENTRIES or alternate_ids is not None:
        check_ball_training_route(read_span, read)
    for (item, element), entry in TRAINED_BALL_ENTRIES.items():
        item_action_flags(item, items, handlers, MAGIC_BALL_HANDLER)
        if item >= 16 or element not in (1, 2, 4):
            raise ValueError('Dungeon magic-ball training claim lies outside the handler branches')
        # On feeding a sufficiently charged ball, one elemental flag selects
        # the variant of the ability written to the familiar's empty slot.
        bank = 3 * (item - 1) + element.bit_length() - 1
        if bank in entries:
            raise ValueError('Dungeon magic-ball training claim duplicates a primary selector')
        entries[bank] = entry

    if alternate_ids is not None:
        check_equipped_familiar_route(read_span, read)
        for selector, entry in EQUIPPED_FAMILIAR_SPELL_ENTRIES.items():
            if not 0 < selector < len(alternate_ids) or selector > 3 * 15:
                raise ValueError('Dungeon familiar spell selector lies outside the training range')
            item_action_flags((selector - 1) // 3 + 1, items, handlers, MAGIC_BALL_HANDLER)
            bank = alternate_ids[selector]
            bank = EQUIPPED_SPELL_SUBSTITUTIONS.get(bank, bank)
            if bank in entries:
                raise ValueError('Dungeon magic-ball training claim duplicates a spell bank')
            entries[bank] = entry
    return entries


def check_spell_module_reads(records, executable, volume, registry, read):
    """Authenticate the spell banks with registered loader and entry evidence."""
    check_resource_descriptor_packer(executable)
    for name, (start, length, expected) in SPELL_MODULE_READERS.items():
        check_reader(read('dungeon', start, length), length, expected, name)

    # The primary table numbers banks from one. The alternate path can use its
    # table value directly before considering the linked-actor substitutions.
    words = {selector - 1: word for selector, word in PRIMARY_SPELL_MODULE_ENTRIES.items()}
    alternate_ids = read('dungeon', *SPELL_RESOURCE_IDS)
    alternate = alternate_ids[SPELL_MODULE_SELECTOR]
    if alternate in words:
        raise ValueError('Dungeon spell module record differs from the resource selector')
    words[alternate] = SPELL_MODULE_ENTRY_WORD
    ball_entries = magic_ball_spell_entries(executable, read, alternate_ids=alternate_ids)
    if words.keys() & ball_entries.keys():
        raise ValueError('Dungeon spell module record differs from the resource selector')
    first, length = volume
    size = SPELL_MODULE_SECTORS * SECTOR_BYTES
    starts = {bank: (SPELL_MODULE_FIRST_LBA + bank * SPELL_MODULE_SECTORS - first) * SECTOR_BYTES
              for bank in words.keys() | ball_entries.keys()}
    actual = {row['group']: (row['container'], row['foff'], row['size']) for row in records}
    expected = {bank: ('dungeon', start, size) for bank, start in starts.items()}
    if (len(actual) != len(records) or actual != expected
            or any(not 0 <= start <= length - size for start in starts.values())):
        raise ValueError('Dungeon spell module record differs from the resource selector')

    ranges = []
    for bank, start in sorted(starts.items()):
        payload = read('dungeon', start, size)
        address, = struct.unpack_from('<I', payload)
        offset = address - SPELL_MODULE_BASE
        joined = bank in words and registry.get(words[bank], {}).get('row_kind') != 'data'
        if bank in ball_entries:
            owner = ball_entries[bank]
        elif joined:
            owner = words[bank]
        else:
            word = registry.get(words[bank], {})
            if (word.get('kind') != 'overlay' or word.get('container') != 'dungeon'
                    or word.get('row_kind') != 'data' or word.get('data_kind') != 'entry'
                    or word.get('ownership_status') != 'evidenced' or not word.get('exists') or not word.get('c_path')
                    or (word.get('foff'), word.get('true_name')) != (start, f'D_{SPELL_MODULE_BASE:08X}')
                    or word.get('size') not in (4, 8) or word['size'] > offset):
                raise ValueError(f'Dungeon spell module entry in bank {bank} differs from its registered body')
            owner = word.get('owner')
        body = registry.get(owner)
        matches = registered_body_matches(body, address, start + offset, size - offset)
        if joined and offset == 4 and not matches:
            # The row of a routine right after the word starts at the bank and holds both.
            matches = registered_body_matches(body, SPELL_MODULE_BASE, start, size) and body['size'] > offset
        if not 4 <= offset < size or offset % 4 or not matches:
            raise ValueError(f'Dungeon spell module entry in bank {bank} differs from its registered body')
        if bank in ball_entries and owner in MAGIC_BALL_SPELL_ENTRY_WORDS:
            word = registry.get(MAGIC_BALL_SPELL_ENTRY_WORDS[owner], {})
            if (word.get('kind') != 'overlay' or word.get('container') != 'dungeon'
                    or word.get('row_kind') != 'data' or word.get('data_kind') != 'entry'
                    or word.get('ownership_status') != 'evidenced' or not word.get('exists') or not word.get('c_path')
                    or (word.get('foff'), word.get('size'), word.get('true_name'), word.get('owner'))
                    != (start, 4, f'D_{SPELL_MODULE_BASE:08X}', owner)
                    or not word.get('gate_config') or word['gate_config'] != body.get('gate_config')):
                raise ValueError(f'Dungeon magic-ball entry word in bank {bank} differs from its registered owner')
        ranges.append([start, start + size])
    return ranges


def check_sprite_bundle_payload(data):
    """Bound the VRAM row the bundle loader uploads before relocation."""
    if len(data) < 0x28:
        raise ValueError('indexed sprite payload is missing its header')
    offset, width_blocks = struct.unpack_from('<ii', data, 0x1c)
    if not 0x28 <= offset < offset + width_blocks * 32 <= len(data):
        raise ValueError('indexed sprite upload row lies outside the disc read')


def check_dungeon_startup_payload(group, data):
    """Check the two raw menu uploads and the other lists used at reset."""
    if group >= len(DUNGEON_STARTUP_MENU_ROWS):
        check_dungeon_graphics_payload(data)
        return
    # The raw upload extends past the transferred bytes by the size of the
    # command header and terminator. The menu streams end inside the read.
    header = (5, 16, 20, 320, DUNGEON_STARTUP_MENU_ROWS[group], 64, 128, 0, 0)
    if len(data) != 64 * 128 * 2 or struct.unpack_from('<HHIhhhhHH', data) != header:
        raise ValueError('Dungeon startup menu upload differs from the expected command')


def check_dungeon_graphics_payload(data, *, floor_package=False, allowed=(1, 2, 7, 8)):
    """Verify each source and destination for the reviewed Dungeon graphics lists.

    Command 1 decodes an image and uploads it, command 5 uploads an image stored raw, and commands 2, 7 and 8
    upload palette rows (run_image_load_commands).
    """
    record = struct.Struct('<HHIhhhh')
    commands = []
    first_source = len(data)
    for cursor in range(0, len(data), record.size):
        if cursor + 4 > first_source:
            raise ValueError('Dungeon graphics command list has no terminator before its payload')
        command, step = struct.unpack_from('<HH', data, cursor)
        if (command, step) == (0, 0):
            break
        if command not in allowed or step != record.size or cursor + step > first_source:
            raise ValueError('invalid Dungeon graphics command')
        _, _, source, x, y, width, height = record.unpack_from(data, cursor)
        if not cursor + step + 4 <= source < len(data):
            raise ValueError('Dungeon graphics source lies outside its payload')
        first_source = min(first_source, source)
        commands.append((command, source, x, y, width, height))
    else:
        raise ValueError('Dungeon graphics command list has no terminator')
    if not commands:
        raise ValueError('Dungeon graphics command list is empty')
    if floor_package:
        shapes = [(kind, x, y, w, h) for kind, _, x, y, w, h in commands]
        if (shapes[:2] != [(1, 768, 0, 64, 128), (1, 768, 64, 64, 128)] or len(shapes) != 3
                or shapes[2] not in ((2, 0x7bc0, 16, 0, 0), (7, 0x7bc0, 16, 0, 0))):
            raise ValueError('Dungeon floor package has different image or palette commands')

    sources = sorted({source for _, source, *_ in commands} | {len(data)})
    next_source = dict(zip(sources, sources[1:]))
    for command, source, x, y, width, height in commands:
        if command in (1, 5) and not (0 <= x < x + width <= 1024 and 0 <= y < y + height <= 512):
            raise ValueError('Dungeon graphics image lies outside VRAM')
        if command == 5:
            if source + width * height * 2 > len(data):
                raise ValueError('Dungeon graphics raw image lies outside its transfer')
        elif command == 1:
            # The floor packages fill only half of each requested upload.
            decoded_size = width * height if floor_package else width * height * 2
            decoded, _ = decode(data[source:next_source[source]], decoded_size)
            if len(decoded) != decoded_size:
                raise ValueError('Dungeon graphics image has the wrong decoded size')
        else:
            slot = (x - 0x7000) >> 6
            left = ((slot & 0x40) << 1) + ((x & 0x3f) << 4)
            # Palette commands may alias another command's input or read
            # through the next source offset. Bound them to the transfer.
            if (not 0 <= slot < 128 or not 0 < y <= (1024 - left) // 16
                    or source % 2 or source + y * 32 > len(data)):
                raise ValueError('Dungeon graphics palette lies outside VRAM or its transfer')


DISPATCH_FILE_LIST = 'dispatch_file_list_read'
# Dispatch entries 2 and 3 share one record; load_dispatch_entry_files passes each descriptor of the record's
# zero-terminated file list to file_load_com, which reads it to the GPU scratch buffer and runs the image command
# list at its start (run_image_load_commands). Every captured session read the files of this list.
DISPATCH_FILE_LIST_ENTRIES = (2, 3)
DISPATCH_FILE_LIST_LIMIT = 16
DISPATCH_FILE_READERS = {'load_dispatch_entry_files': TOWN_MAP_FILE_EXEC_READERS[2][1:], **DUNGEON_GRAPHICS_READERS}


def dispatch_file_list_transfers(executable, volumes, read_slice):
    """Follow the shared dispatch record to its file list and check each read and its image commands."""
    read_span = executable_reader(executable)
    for name, (address, size, digest) in DISPATCH_FILE_READERS.items():
        check_reader(read_span(address, size), size, digest, name)

    def read(address):
        return struct.unpack('<I', read_span(address, 4))[0]

    records = {read(TOWN_DISPATCH_RECORDS + 12 * entry + 4) for entry in DISPATCH_FILE_LIST_ENTRIES}
    if len(records) != 1 or not all(records):
        raise ValueError('dispatch entries no longer share one file list record')
    files = read(records.pop() + 12)
    spans = {}
    for index in range(DISPATCH_FILE_LIST_LIMIT + 1):
        descriptor = read(files + 4 * index)
        if not descriptor:
            break
        if index == DISPATCH_FILE_LIST_LIMIT:
            raise ValueError('dispatch file list has no terminator')
        packed, lba = read(descriptor), read(descriptor + 4)
        if packed & 0x7fffff or not packed >> 23:
            raise ValueError('dispatch file list read does not go to the scratch buffer')
        size = (packed >> 23) * SECTOR_BYTES
        hits = [(family, (lba - first) * SECTOR_BYTES) for family, (first, length) in volumes.items()
                if 0 <= (lba - first) * SECTOR_BYTES <= length - size]
        if len(hits) != 1:
            raise ValueError('dispatch file list read lies outside a single disc container')
        family, start = hits[0]
        check_dungeon_graphics_payload(read_slice(family, start, size), allowed=(1, 2, 5))
        spans.setdefault(family, []).append([start, start + size])
    if not spans:
        raise ValueError('dispatch file list is empty')
    return spans


def dispatch_file_list_ranges(root, disc_root, executable, containers):
    """{container: extents} of the dispatch file list reads, checked against the disc image and its files."""
    disc_path = Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')
    with Disc(disc_path) as disc:
        volumes = {family: disc.locate(name) for family, name in VOLUMES.items()}
        if any(size != containers[family][0] for family, (_, size) in volumes.items()):
            raise ValueError('resource disc directory differs from the registered containers')

        def read_slice(family, start, size):
            name = VOLUMES[family]
            with (disc_root / FILES[name]).open('rb') as extracted:
                extracted.seek(start)
                data = extracted.read(size)
            if len(data) != size or disc.slice(name, start, size) != data:
                raise ValueError(f'{family}: resource read differs from the extracted disc bytes')
            return data

        return dispatch_file_list_transfers(executable, volumes, read_slice)


def check_town_runtime_payload(data):
    """Check the one or two compressed pixel blocks in a runtime resource."""
    record = struct.Struct('<HHii')
    sources = []
    for cursor in range(0, 3 * record.size, record.size):
        if cursor + 4 > len(data):
            raise ValueError('truncated Town runtime resource command list')
        command, step = struct.unpack_from('<HH', data, cursor)
        if command == 0:
            break
        if (len(sources) == 2 or command != 3 or step != record.size
                or cursor + record.size > len(data)):
            raise ValueError('invalid Town runtime resource command')
        _, _, source, destination = record.unpack_from(data, cursor)
        if destination != len(sources) * TOWN_RUNTIME_BLOCK_BYTES:
            raise ValueError('Town runtime resource command writes outside its expected pixel block')
        sources.append(source)
    if not sources:
        raise ValueError('Town runtime resource command list is empty')
    for start, end in zip(sources, [*sources[1:], len(data)], strict=True):
        if not cursor + 4 <= start < end <= len(data):
            raise ValueError('Town runtime resource stream lies outside its payload')
        decoded, _ = decode(data[start:end], TOWN_RUNTIME_BLOCK_BYTES)
        if len(decoded) != TOWN_RUNTIME_BLOCK_BYTES:
            raise ValueError('Town runtime resource stream has the wrong pixel block size')


def check_chunk_payload(data, remaining):
    """Decode each separately transferred chunk within the remaining RAM."""
    for offset in range(0, len(data), CHUNK_BYTES):
        decoded, _ = decode(data[offset:offset + CHUNK_BYTES], remaining)
        if not decoded:
            raise ValueError('packed resource chunk decodes to an empty buffer')
        remaining -= len(decoded)
    return remaining


def checked_ranges(root, disc_root, records, executable, containers, *, registry=None):
    if not records:
        return {}
    disc_path = Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')
    ranges = {}
    with Disc(disc_path) as disc:
        volumes = {family: disc.locate(name) for family, name in VOLUMES.items()}
        if any(size != containers[family][0] for family, (_, size) in volumes.items()):
            raise ValueError('resource disc directory differs from the registered containers')
        categories = {row['category'] for row in records}

        def checked_slice(family, start, size):
            name = VOLUMES[family]
            with (disc_root / FILES[name]).open('rb') as extracted:
                extracted.seek(start)
                data = extracted.read(size)
            if len(data) != size or disc.slice(name, start, size) != data:
                raise ValueError(f'{family}: resource read differs from the extracted disc bytes')
            return data

        spell_records = [row for row in records if row['category'] == SPELL_MODULE_READ]
        if spell_records:
            spans = check_spell_module_reads(spell_records, executable, volumes['dungeon'], registry or {}, checked_slice)
            ranges.setdefault('dungeon', {})[SPELL_MODULE_READ] = spans
            records = [row for row in records if row['category'] != SPELL_MODULE_READ]
        town = floor_module = floor_descriptors = callback_descriptors = package_selectors = None
        if categories.intersection({TOWN_CHARACTERS, TOWN_CHUNKS, TOWN_SETUP, TOWN_BUILDINGS}):
            town = (disc_root / FILES[VOLUMES['town']]).read_bytes()
            town_tables = []
            if TOWN_CHARACTERS in categories:
                town_tables.append((TOWN_RESOURCE_CATALOG, 14 * 4))
            if TOWN_CHUNKS in categories:
                town_tables.extend((TOWN_MAP_VARIANTS, TOWN_CHUNK_TABLES))
            if TOWN_SETUP in categories:
                town_tables.extend((address, 8) for owner, address, _ in TOWN_SETUP_DESCRIPTORS if owner == 'town')
            if TOWN_BUILDINGS in categories:
                town_tables.extend((address, 8) for address, _ in TOWN_BUILDING_DESCRIPTORS)
                check_town_building_readers(executable, checked_slice)
            for address, size in town_tables:
                offset = address - TOWN_ENGINE_DELTA
                if disc.slice(VOLUMES['town'], offset, size) != town[offset:offset + size]:
                    raise ValueError('Town resource catalog differs from the extracted disc bytes')
        graphics_reads = categories.intersection((DUNGEON_STARTUP_READ, FLOOR_PACKAGE_READ))
        floor_readers = graphics_reads | {CALLBACK_MODULE_READ}
        if categories.intersection((*FLOOR_CATEGORIES, FLOOR_MODULE_READ, *floor_readers)):
            floor_descriptors = checked_slice('dungeon', FLOOR_MODULE_DESCRIPTOR, 16)
        if categories.intersection(FLOOR_CATEGORIES):
            packed, lba = struct.unpack_from('<II', floor_descriptors)
            first, _ = volumes['dungeon']
            module = ((lba - first) * SECTOR_BYTES, (packed >> 23) * SECTOR_BYTES)
            if module != FLOOR_MODULE or 0x80000000 | (packed & 0x7fffff) != FLOOR_MODULE_BASE:
                raise ValueError('Dungeon floor module descriptor differs from its catalog placement')
            floor_module = checked_slice('dungeon', *module)
        if categories.intersection(floor_readers):
            floor_reads = transfer_table(executable, volumes, {FLOOR_MODULE_READ},
                                         floor_descriptors=floor_descriptors)
        if CALLBACK_MODULE_READ in categories:
            callback_descriptors = read_callback_module_descriptors(floor_reads, checked_slice)
        if graphics_reads:
            check_dungeon_graphics_readers(executable)
        if DUNGEON_STARTUP_READ in categories:
            check_dungeon_startup_readers(floor_reads, checked_slice)
        if FLOOR_PACKAGE_READ in categories:
            package_selectors = read_floor_package_selectors(executable, floor_reads, checked_slice)
        town_reads = categories.intersection(TOWN_READ_DESTINATIONS)
        town_module_descriptors = (read_town_module_descriptors(executable, volumes, town_reads, checked_slice)
                                   if town_reads else None)
        catalog_lbas = None
        if categories.intersection((TOWN_CATALOG_MODULE, TOWN_CATALOG_TEXTURE)):
            check_town_catalog_scene_reader(executable)
        if TOWN_CATALOG_TEXTURE in categories:
            catalog_module = transfer_table(executable, volumes, {TOWN_CATALOG_MODULE})[TOWN_CATALOG_MODULE, 0]
            check_resource_descriptor_packer(executable)
            catalog_lbas = read_town_catalog_lbas(checked_slice(*catalog_module))
        transfers = verify_records(records, executable, volumes, town, floor_module,
                                   floor_descriptors=floor_descriptors, callback_descriptors=callback_descriptors,
                                   package_selectors=package_selectors, catalog_lbas=catalog_lbas,
                                   town_module_descriptors=town_module_descriptors)
        if FLOOR_SPAWNS in categories:
            check_floor_spawn_readers(executable, transfers, checked_slice)
        chunk_space = {}
        for (category, group), (family, start, size) in sorted(transfers.items()):
            data = checked_slice(family, start, size)
            if category == INDEXED_SPRITES:
                check_sprite_bundle_payload(data)
            if category == TOWN_RUNTIME_RESOURCES:
                check_town_runtime_payload(data)
            if category == TOWN_CATALOG_TEXTURE:
                check_town_catalog_texture_payload(data)
            if category == DUNGEON_STARTUP_READ:
                check_dungeon_startup_payload(group, data)
            if category == FLOOR_PACKAGE_READ:
                check_dungeon_graphics_payload(data, floor_package=True)
            if category in CHUNK_OUTPUT_LIMITS:
                key = category, group // 2
                remaining = chunk_space.get(key, CHUNK_OUTPUT_LIMITS[category])
                chunk_space[key] = check_chunk_payload(data, remaining)
            ranges.setdefault(family, {}).setdefault(category, []).append([start, start + size])
    return ranges
