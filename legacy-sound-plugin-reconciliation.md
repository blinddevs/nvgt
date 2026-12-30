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

## The include: what was broken, and what it does now

`release/include/legacy_sound_pool.nvgt` is the pre-0.90.0 sound API kept for projects written against it. It
had stopped compiling: it called `sound::set_position`, `sound::set_fx` and `sound::push_memory`, none of which
the current engine registers. With the `pack` alias in place the pack errors went away and the compiler then
reported seven errors: `set_position` at lines 128, 132, 134 and 161, `set_fx` at lines 314 and 644, and
`push_memory` at line 459.

It compiles again. What each of the three became:

- `set_position(listener x, y, z, sound x, y, z, rotation, pan_step, volume_step)` has no single replacement.
  The current engine puts a sound in absolute space and leaves pan and volume to the mixer, so the include now
  has an `apply_position` method that says where the sound is, hands `pan_step` and `volume_step` over as
  `directional_attenuation_factor` and `rolloff`, and calls `set_position_3d`. That is the block
  `sound_pool.nvgt` already uses for the same job, not an invention. The four call sites keep their old
  arguments.
- `set_fx("$amp:volume:" + amp)` in `set_sounds_amp` maps straight onto `set_volume(amp)`, the current call for
  the same thing.
- The `fx` string array in `play_extended` does nothing. Those strings are effect chains for the old fx parser
  and the current engine has no fx string parser; `sound_pool.nvgt` leaves the same block commented out with
  the same note. The parameter stays so old calls still compile.
- `sound_push_memory` is unimplemented. `stream_pcm(memory_buffer<uint8>, sample_rate, channels)` is the
  current operation of the same kind, but it has no `stream_end` and takes typed frames rather than a string of
  bytes, so a straight swap would quietly change what the caller asked for. It returns false and says why in
  the file.

Evidence: with the patched include, compiling a file whose only content is the include reports no errors on the
Linux build of a6a98f1 (NVGT 0.90.0-dev, 29 December 2026). `test/case/legacy_sound_pool.nvgt` keeps it that
way: one case compiles the include, one compiles a project that builds a pool and calls the positioning
methods. Nothing here was heard. This machine has no audio device, so the positioning path is compile-verified
only.

Nothing in the ported-games collection includes this file or calls `sound_push_memory`, `set_sounds_amp` or
`set_fx`, so the breakage was not blocking a port today. It would have blocked the first project that reached
for it.
