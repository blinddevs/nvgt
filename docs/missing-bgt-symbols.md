# What the engine still does not answer for converted BGT ports

This is the complete inventory, as of 1 January 2027, of names that converted ports call and the engine does
not provide. It exists because the alternative is finding them one port at a time, in the order the ports happen
to be run, and calling each discovery a surprise.

## How it was measured

- Engine: `main` at `a8a37544`, the Linux build from the `linux build` job, artifact `18408736280`, binary
  built 2027-01-01 15:10 UTC. It reports itself as `0.90.0-dev`.
- Corpus: `blinddevs/ported-games`, the tree the port lane runs, entry points taken from its `ENTRY-POINTS.txt`.
- Command, for each of the 275 entries:

  ```
  cd <folder> && <engine>/nvgt -c <entry from ENTRY-POINTS.txt>
  ```

  then collecting every line of the form `No matching symbol '<name>'`.

Nothing was changed to measure. This is a compile-time inventory: it says which names the compiler cannot
resolve, not which ports then run correctly once they compile.

## The inventory

| Port | Name | Times | What it looks like |
| --- | --- | --- | --- |
| beatstar-pro-1-3 | `get_size` | 3 | BGT's `string::get_size`, called on a string and compared against 0. **Fixed** on `fix/string-get-size`: the engine answers it as the same value `length` gives. |
| age-of-slaughter | `fight_port_sound` | 3 | A BGT sound-pool call. Same shape of question as `delete_fx` below: a pool method the engine's `legacy_sound_pool` does not carry under that name. |
| beggar-your-neighbor | `tmp2` | 2 | Not a BGT name at all as far as the compiler can see - a symbol the port itself should have declared. Probably a converter gap rather than an engine one; needs one port's source read before anything is added to the engine for it. |
| escape-the-dark-legion | `position_sound_custom_1d` | 2 | A BGT sound-pool call, the 1D variant of positioning a custom sound. |
| escape-the-dark-legion | `get_sound_storage` | 1 | The engine defines `get_sound_storage` inside `#if plugin_legacy_sound` / `#if_not plugin_legacy_sound`, so it exists - the port is probably calling it in a form that does not match, or the include that provides it is not on that port's path. Worth reading the call site before changing anything. |
| firefight | `reset_all_forced_keys` | 1 | A BGT key-state function. The engine has no such name; whether it should is a design question, since BGT's forced-key state is not an engine concept NVGT kept. |
| pontes-backgammon | `delete_fx` | 3 | A BGT sound-pool method for removing an effect. |
| sengokujidai | `refresh_voice_list` | 1 | `tts_voice::refresh_voice_list` was added to the compat layer on 31 December 2026 as a method, because that port calls it as one. It still does not match, so the call site needs reading: it may be calling it on something that is not a `tts_voice`, or with different arguments. |
| pontes-duel | `get_active` | 1 | Called with no arguments on something - `pack`, a sound, or a mixer. `pack_file` has `get_active`; the question is what the port calls it on. |

Eight ports, nine names. One of them is already fixed on a branch, and two more (`get_sound_storage`,
`refresh_voice_list`) are names the engine or the compat layer already defines in some form, so they are likely
call-site mismatches rather than missing API.

## Order to work them

1. `get_size` - done on `fix/string-get-size`, the only string method in the list.
2. `refresh_voice_list` - the compat layer already owns `tts_voice`, so a mismatch there is most likely our own
   change not fitting, and it is the cheapest to settle.
3. The sound and key names as one group - `fight_port_sound`, `position_sound_custom_1d`, `delete_fx`,
   `get_active`, `reset_all_forced_keys` - because they are one question asked five ways: how much of BGT's sound
   pool and key state the engine should carry under BGT's names.
4. `tmp2` last, and probably not in the engine at all: it is not a BGT name.

## Keeping this current

Re-run the command above against a fresh build and update the table. The value of the file is that it is
complete, so a name that gets added or removed should be reflected here in the same change that does it.
