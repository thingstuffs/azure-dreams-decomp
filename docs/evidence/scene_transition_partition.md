# Scene transition recipe partition

The scene_transition owner compiles these helpers from `src/slus/code.c` with
`2.7.2-cdk` and `-G0` for both the compiler and assembler.

- `clear_card_server_initialized_flag`
- `create_resource_transition_for_descriptor_check`
- `create_resource_transition_card`
- `create_resource_transition_task`

The other 9 functions in the group have their own translation units.
The collector remainder keeps its positive threshold because other helpers
depend on small data. The partition owns no storage. The emitted coverage
check verifies that each function has one owner. An image match alone
cannot establish an original translation unit boundary.

## Threshold evidence

Attribution for this group is **small data off; probable, per-function controls**.
With the declarations and boundaries fixed, all 13 functions matched their
reference text and relocations at `-G0`. At the default threshold 10 matched.
The exceptions were `clear_card_server_initialized_flag`,
`load_transition_image_and_begin_data_read` and
`set_object_and_global_removal_flag`. They access single words of card,
scratch and removal state. The other ten functions match at either setting,
so the comparison cannot establish their historical flags individually.
