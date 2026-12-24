#!/usr/bin/env python3
"""Map an overlay or gate name to its container family (main, town, dungeon, ovmovie)."""

from __future__ import annotations

FAMILIES = ("main", "town", "dungeon", "ovmovie")


def family_for(name: str) -> str:
    """Map an overlay/gate name to its container family.

    Accepts plain family names and gate/overlay names derived from them:
    'main', 'main_boot', 'main_7fdd' -> 'main'; 'town', 'town_scene_3e' ->
    'town'; 'dungeon', 'dungeon_engine', 'dungeon_deep_0a68' -> 'dungeon';
    'ovmovie' -> 'ovmovie'.
    """
    base = str(name).strip().lower()
    for fam in FAMILIES:
        if base == fam or base.startswith(fam + "_"):
            return fam
    raise ValueError(f"cannot map overlay name {name!r} to a container family")
