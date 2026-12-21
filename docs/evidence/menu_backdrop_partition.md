# Menu backdrop recipe partition

The menu_backdrop owner compiles these helpers from `src/slus/code.c` with
`2.7.2-cdk` and `-G0` for both the compiler and assembler.

- `build_menu_backdrop_display_buffers`
- `link_menu_backdrop_display_nodes`
- `set_menu_backdrop_owner`

The other 11 functions in the group have their own translation units.
The collector remainder keeps its positive threshold because other helpers
depend on small data. The partition owns no storage. The emitted coverage
check verifies that each function has one owner. An image match alone
cannot establish an original translation unit boundary.

## Threshold evidence

Attribution for this group is **small data off; probable, per-function controls**.
With the declarations and boundaries fixed, all 14 functions matched their
reference text and relocations at `-G0`. At the default threshold 13 matched.
Only `set_object_cleanup_flag`, which uses the resident flag word, differed.
The other functions match at either setting, so the comparison cannot
establish their historical flags individually. The paged item action labels
have a separate menu reader and supply no evidence for this threshold.
