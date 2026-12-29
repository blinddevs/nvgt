# The legacy sound plugin cannot load, and what it would take to fix

Found while adding the BGT `pack` type. Recorded rather than started: it is a sound-model change, not a
compat-layer change, and it should be taken on deliberately.

## The problem

`#pragma plugin legacy_sound` adds the plugin to the load list and defines `plugin_legacy_sound` for the
preprocessor, which is how the `#if plugin_legacy_sound` branches in our includes are meant to be reached.
Adding that pragma to `bgt_compat.nvgt` and compiling a two-line project fails immediately:

    file: Property, line 1
    ERROR: Name conflict. 'sound_default_mixer' is a global property.

The plugin and the engine both register the same names. Comparing every registration in
`plugin/legacy_sound/*.cpp` against every registration in `src/*.cpp` gives five collisions:

    plugin/legacy_sound/sound.cpp          src/sound.cpp
    sound                                  sound            (object type)
    mixer                                  mixer            (object type)
    mixer@ sound_default_mixer             mixer@ sound_default_mixer
    float get_sound_master_volume() property
    bool get_sound_global_hrtf() property

So the plugin does not just add names beside the engine's; it re-registers the engine's own `sound` and
`mixer` types. That is why no include in the tree can reach the plugin's branches: the plugin cannot load
into this engine at all, and every `#if plugin_legacy_sound` branch is dead code today.

## What fixing it would revive

- `bgt_compat.nvgt` line 240: the legacy `pack` type, `open_pack`, `set_sound_storage` and
  `set_sound_decryption_key`, instead of the `pack_file` fallback at line 268.
- `menu.nvgt` lines 43 and 208: the legacy menu sound paths.
- `number_speaker.nvgt` line 25: the legacy number speaker path.
- The plugin's own surface, which includes `load_url`, the BGT sound object and its mixer.

## What it would cost

The five collisions are not five small renames. `sound` and `mixer` are the two types that carry the whole
sound model, and the plugin's versions are BGT's (BASS based, with its own pack, 3d panner and mixer
semantics) while the engine's are the modern ones. Making them coexist needs a decision that this document
does not make: either the plugin owns those type names in a build configured for it, or the plugin's types
are renamed and the compat layer maps the BGT names onto whichever model is present.

The second is more work but keeps one binary able to do both. It also means the `#if plugin_legacy_sound`
branches become real code paths that need tests, where today they are never compiled.

## The temporary alias, and when it comes out

Until this is done, the engine registers its own C++ pack class under both `pack_file` and `pack` (see
`register_pack_type` in `src/pack.cpp`), because BGT projects say `pack` and nothing can load the plugin
that would otherwise provide it. That alias is a stopgap: when the plugin reconciliation lands, the `pack`
alias comes out of `src/pack.cpp` and the name comes from the plugin like every other BGT sound name.
Leaving it in after that would mean two owners for one name, which is how a workaround outlives the reason
it was made.

## What still blocks the include, separately from pack

`release/include/legacy_sound_pool.nvgt` does not compile past the sound API it was written against. With the
`pack` alias in place the pack errors are gone, and the compiler then reports three methods this engine does
not register:

- `sound::set_position`, called at lines 128, 132, 134 and 161
- `sound::set_fx`, called at lines 314 and 644
- `sound::push_memory`, called at line 459

Measured locally with the Linux build of a6a98f1 (NVGT 0.90.0-dev, built 29 December 2026): compiling a file
whose only content is `#include "legacy_sound_pool.nvgt"` reports those errors and nothing about pack. Before
the alias, the same command stopped at `Identifier 'pack' is not a data type` first, so the pack errors were
hiding the rest.

This is not a pack problem and the alias cannot fix it. Bringing the include back means deciding what
`set_position`, `set_fx` and `push_memory` become in the current sound model, which keeps position, fade,
effects and streamed PCM as separate calls. That is its own job, and the test in `test/case/pack_type.nvgt`
asserts only the pack surface the include needs until then.
