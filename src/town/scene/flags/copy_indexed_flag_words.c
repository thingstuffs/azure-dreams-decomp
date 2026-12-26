#include "town/scene/flags/indexed_flag_data.h"

/* Entry of a draft scene program: keeps the packet flgtst passes. */
void keep_flag_test_call(SceneFlagTestCall *call) { devkit_flag_test_call = *call; }
