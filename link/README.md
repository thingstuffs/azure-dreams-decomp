# Byte maps

`link/<container>/` says for every byte of the five disc containers what it is: compiled code, library code,
data, padding, leftover or unknown. The maps hold sizes and hashes, no game data. They are written by
`tools/census/regenerate.py`. Only the images named in [physical_roots.json](physical_roots.json) may be added up;
the others overlap. See [link lists and byte maps](../docs/LINK_LISTS.md) for the format and the commands.
