# What the engine still does not answer for converted BGT ports

This is the complete inventory, as of 1 January 2027, of names that converted ports call and the engine does
not provide. It exists because the alternative is finding them one port at a time, in the order the ports happen
to be run, and calling each discovery a surprise.

## How it was measured

- Engine: `main` at `140f0e17`, the Linux build from the `linux build` job of run `53162026550`, artifact
  `18411241306`. It reports itself as `0.90.0-dev`, built 2027-01-01 15:57 UTC.
- Corpus: `blinddevs/ported-games`, the tree the port lane runs, entry points taken from its `ENTRY-POINTS.txt`,
  339 entries.
- Command, for each of the 339 entries:

  ```
  cd <folder> && <engine>/nvgt -c <entry from ENTRY-POINTS.txt>
  ```

  then collecting every line of the form `No matching symbol '<name>'`.

Nothing was changed to measure. This is a compile-time inventory: it says which names the compiler cannot
resolve, not which ports then run correctly once they compile.

The first sweep of this file was measured on `a8a37544` against 275 entries. This one is measured after the
first two fixes landed and after the corpus grew, so the counts are not comparable to that first table; the
names are.

## Result

329 of the 339 entries resolve every name. Ten ports still stop at a name.

| Port | Name | Times | What it is |
| --- | --- | --- | --- |
| age-of-slaughter | `fight_port_sound` | 9 | Not a BGT name. It is the port lane's own rename of a `sound_pool` member, declared in two classes at `includes/classes.nvgt:364` and `:528`; the class that uses it at `includes/fight.nvgt:16` and `includes/classes.nvgt:61` does not declare it. Port-side: the rename reached two classes and not the third. |
| beggar-your-neighbor | `tmp2` | 2 | Not a BGT name. An undeclared local: `tmp2 = h;` at `byn.nvgt:32` with no declaration. Converter gap. |
| escape-the-dark-legion | `get_sound_storage` | 4 | The port carries its own `bgt_compat.nvgt`, which defines this at `:241` and `:289`, and the engine's copy defines it the same way. Nothing includes it: this port's entry point is `includes/sound_pool.nvgt`, an include rather than a main unit, because the main unit was never recovered. Recovery gap. |
| escape-the-dark-legion | `position_sound_custom_1d` | 3 | The port defines it itself at `includes/sound_positioning.nvgt:10`, and that file is not included by anything. Same recovery gap. |
| escape-the-dark-legion | `position_sound_custom_2d` | 1 | Same: defined at `includes/sound_positioning.nvgt:46`, not included. |
| firefight | `reset_all_forced_keys` | 1 | A BGT name, and 221 ports carry it in their own shims as an empty function, because NVGT has no forced-key state to clear. firefight's `port_shims.nvgt` is still the placeholder with no shims in it. One line in the port. |
| pontes-backgammon | `add_fx` | 3 | Save-file obfuscation helpers, not screen effects. The bodies are missing from the recovered source and no sample save file exists to read the algorithm from, as `KNOWN-FAILURES.txt` records. Blocked on data, not on the engine. |
| pontes-backgammon | `delete_fx` | 5 | Same family as `add_fx`. |
| pontes-backgammon | `get_MOUSE_Z` | 1 | A real engine gap: NVGT has no mouse position API at all, so `get_MOUSE_X`, `get_MOUSE_Y` and `get_MOUSE_Z` cannot resolve. |
| pontes-duel | `get_active` | 1 | Called on a `tts_voice` - the same object's `get_speaking()` at line 727 resolves. The engine registers `get_active` on the legacy `sound` and `pack` classes, not on `tts_voice`. The only engine-side name in this batch that is cheap to settle, and it needs BGT's meaning of `active` on a voice before it is written. |
| temporal | `tmp11`, `tmp16`, `tmp17`, `tmp22`, `tmp26`, `tmp3`, `tmp4`, `tmp5`, `tmp6` | 8, 3, 2, 2, 1, 4, 2, 2, 2 | Undeclared locals, the same converter gap as `tmp2`. New to this sweep: the corpus grew. |
| triastra | `local_29`, `local_30` | 8, 8 | Undeclared locals, same family. |

Ten ports, twenty-one distinct names, in three families: undeclared locals (`tmp2` and the
`temporal`/`triastra` set), port-side definitions that are present but not reachable (`get_sound_storage`,
`position_sound_custom_1d`, `position_sound_custom_2d`, `reset_all_forced_keys`), and game-local symbols that
were never BGT API (`fight_port_sound`, `add_fx`, `delete_fx`). Two names are the engine's: `get_MOUSE_Z` and
`tts_voice::get_active`.

## Fixed, and how it was proven

| Name | Commit | Proof |
| --- | --- | --- |
| `string::get_size` | `f164b64c` | `beatstar-pro-1-3` compiles past it on the fixed build and now stops at `tone_synth::freq_ms(string, const double)`. Case `test/case/string_get_size.nvgt`; suite 175 of 200 passed, 0 failed. |
| `tts_voice::refresh_voice_list` | `140f0e17` | `sengokujidai` compiles past it and now stops at `Identifier 'goto' is not a data type` and one `uint64[]` to `uint[]` conversion. Case `test/case/tts_refresh_voice_list.nvgt`; suite 175 of 200 passed, 0 failed. |

The two ports those fixes unblocked now stop on something else, which is what a working fix looks like: the
name that was missing is gone from the compiler's output and the next real gap is showing.

`beatstar-pro-1-3`'s next stop is open. Its `soundtrack` class builds a string of comma-separated frequencies
(`"1, 3, 5, ... 111"`) and passes it to `synth.freq_ms(freqs, 180.0)`. The engine's `freq_ms` takes
`(double freq, int ms)`, and its `note_ms` takes a string. So either the port's recovered code picked the wrong
method or BGT's `freq_ms` took a list; that needs the call site read before anything is added.

## Order to work them

1. The undeclared locals (`tmp2`, `temporal`, `triastra`) as one converter fix, since they are one bug.
2. The port-side definitions that are not reachable: `escape-the-dark-legion`'s recovery and `firefight`'s empty
   shim. Neither is engine work.
3. `tts_voice::get_active`, once BGT's meaning of `active` is established.
4. The mouse position API (`get_MOUSE_X`, `get_MOUSE_Y`, `get_MOUSE_Z`), the one real engine gap left here.
5. `add_fx` and `delete_fx` stay blocked until a save file exists to read the algorithm from.

## Keeping this current

Re-run the command above against a fresh build and update the table. The value of the file is that it is
complete, so a name that gets added or removed should be reflected here in the same change that does it.
