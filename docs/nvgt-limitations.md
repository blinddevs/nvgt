# NVGT fork limitations

This is the list that governs `blinddevs/nvgt`. It exists because the same list kept being carried around in
task notes and conversations, and a list like that cannot be read by the run that needs it. Every entry is
either **fixed**, **open**, or **open with a reason** - and an entry is only fixed when a green CI run on
`main` says so, not when a branch is written.

The rule this fork works to: **a green run means merged in the same session.** On 30 December three fixes were
green and sitting unmerged, one of them since 23 December, so a proven fix was invisible to every player for a
week. A branch with a green run that nobody merged is a failure, not progress.

## Fixed

### HTTPS certificate verification
- **Fixed 30 December 2026**, `b4ec932f` on `main`.
- Before this, every HTTPS call from an NVGT program accepted an impostor certificate. The badssl check in the
  Windows job now refuses expired, self-signed, untrusted-root, revoked and wrong-host certificates, while
  ordinary HTTPS still works and `ssl_verify_certificates=false` still turns verification off.
- Proof: the Windows job's badssl step, which runs against the built engine rather than the source.

### HMAC-SHA256 and PBKDF2
- **Merged 31 December 2026**, `a6880bb0` (branch `fix/hmac-pbkdf2`, green since 30 December).
- Adds `string_hmac_sha256` and `string_pbkdf2` to the security functions, backed by `src/hash.cpp`.

### Linux debug build
- **Merged 31 December 2026**, `2fc0f3b8` (branch `ci/linux-debug-build`).
- A hand-run Linux build with debug symbols, for the runs where a backtrace is the point.

### Community include packs
- **Merged 31 December 2026**, `6e08622e` (branch `includes/packs`).
- Seventeen include files with provenance, deduplicated, so a converted project that expects
  `text_input.nvgt`, `translator.nvgt`, `speedstop.nvgt` or `script_detect.nvgt` finds them.

### Static plugin list read from a tracked file
- **Merged 31 December 2026**, `2b494296` (branch `build/static-plugin-list`).
- `SConstruct` now reads the static plugin list from a tracked file as well as the gitignored one, so a fresh
  clone builds the same plugin set as a working tree.

### Windows legacy sound build
- **Merged 31 December 2026**, `d729f8c6` (branch `fix/windows-legacy-sound`).
- The Windows counterpart of `linux-legacy-sound.yml`, so the legacy sound configuration is built and tested
  on both platforms rather than one.

## Open, with the evidence on both sides

### What `string_split` does with an empty string
- **Reverted 1 January 2027**, to the behaviour the corpus was built against: an empty string gives no parts.
  `c17bdd19` (31 December 2026) had changed it to give one empty part.
- The case for the change, as it was made: converted games index the result directly - `parsed[0]` on a line read
  from a config file - so a blank line would throw "Index out of bounds". One converted BGT MMORPG was counted at
  **353 call sites** that would each be a crash waiting for a blank line. That was a count of call sites and an
  inference from them; no game was watched crashing.
- The case against it, measured on 1 January 2027 by the port lane: 66 ports, same tree, same rig, same script,
  old engine (`83b0a8ed`, 15 December) against the new one. **13 ports that spoke were silent**, and **no port
  gained anything**. The trace was `island-war` throwing "Index out of bounds" in its own `translate()`, which
  splits every line of a `.lang` file by `___` and reads `q[1]` without a length check: a blank line became a
  one-part array where it had been no part at all.
- The decision, and the shape of it worth keeping: **353 call sites that might crash against 13 games that did.**
  A measurement beats an argument, and this include exists to serve the corpus.
- What is still not measured: what BGT itself does with an empty string, and what it does with `",a"`, `"a,"` or
  `"a,,b"`. This engine's split drops the empty fields in those cases. If a port is ever seen crashing on
  `parsed[0]` over a blank line, that port gets a length check and the include stays as the corpus expects.

## Fixed, with the proof still to come

### A text field that never says its question
- **Fixed on a branch 1 January 2027**, branch `fix/input-box-caption-speech`.
- `input_box()` opens a text field the engine draws itself, and nothing reads it: a screen reader announces
  nothing when it appears. A blind player is asked a question they never hear, types an answer to it, and the
  game judges them on the answer. Measured on Windows with a five line program: `input_box("caption test",
  "please type something")` speaks nothing before it returns, while typing into the field works once it has
  focus. Scale in the ports alone: 828 call sites across 138 games.
- Fix: the engine speaks the caption before the field appears, through the screen reader when there is one and
  through its own voices otherwise, and sends it to a braille display when one is connected. The Apple and
  Android dialogs are native and their screen readers already read them, so nothing is added there.
- The rule against saying it twice, which is the part that had to be got right: many games speak their own
  prompt and then call `input_box()`, so the caption is spoken only when nothing was spoken in the last second
  and the screen reader is not speaking now. The engine keeps that record itself, written by every speech path
  and sampled once a frame so that the end of a long announcement counts as recent too. `input_box_speech(title,
  caption)` returns the text it spoke, or an empty string when it stayed quiet, so both halves are assertable
  without a person typing into a dialog.
- The first version of that rule read the `tts_voice` speaking state as well as the screen reader's, and the
  Windows CI run failed it: the caption stayed quiet for good after an earlier test had spoken. That is the shape
  of the open entry below - a queued sound on a machine with no audio device never drains, so a voice reports
  itself speaking for the rest of the process. The two sources are now tracked apart and the decision asks the
  screen reader directly, which answers about itself and does not get stuck, so a stuck voice can no longer
  silence a caption. Inferred from that run rather than proved on a rig, and worth the same probe the entry below
  asks for.
- Guarded by `test/case/input_box_speech.nvgt`: spoken when speech is idle, quiet right after something was
  spoken, spoken again once the moment has passed, a title that repeats the caption said once, and an empty
  title or caption handled.
- What else it can affect, stated before it landed: every Windows game that opens a text field now hears one
  extra utterance, in the engine's voice when the machine has no screen reader; a game that speaks its own
  prompt within a second of opening the field hears no change; a game that speaks something unrelated within a
  second of opening a field loses that field's caption; and the frame loop now asks the screen reader whether it
  is speaking at most every 50 ms, which is its first call out of process.
- Not proved here: that a real game reaches the field with the caption spoken. The engine test proves the
  decision, not the dialog, and no machine on this side has NVDA and a game to drive.

### The six bgt_compat symbols four ported games stop on
- **Added 31 December 2026**, branch `fix/bgt-compat-eight`.
- Measured from the ports' own compile errors: `get_DIRECTORY_DESKTOP` and `get_DIRECTORY_DESKTOP_VIRTUAL`
  (active-soundscape-engine), `number_to_hex_string` (active-soundscape-engine), `get_MOUSE_X` and
  `get_MOUSE_Y` (minefield), and `refresh_voice_list` as a method on the `tts_voice` object (sengokujidai).
- **Six added, not eight.** `list_sound_devices` and `open_sound_device` (bluesky) were already in
  `bgt_compat.nvgt`, so those two errors came from a build older than the include, not from a missing symbol.
- Desktop paths answer with the empty constants the include already had, and mouse position answers 0: NVGT has
  no portable desktop location and no window-space mouse position, and a guessed value is worse than one a
  game can test for.
- Proof, 31 December 2026, compiling the four against this build: minefield compiles with an empty error list
  as it stands, and bluesky compiles empty once two of its own shims are deleted, because they now collide with
  these. active-soundscape-engine still fails on eleven `var@&` to `dictionary@` conversions and sengokujidai on
  sixteen `goto`s plus a `uint64[]@&` conversion - decompiler classes, not `bgt_compat`, so nothing is missing
  for them here.
- The directory functions answer `DIRECTORY_HOME`, not the empty constant. Empty was tried first and breaks
  real ports: bluesky builds its save paths from the answer, so an empty string roots them at the filesystem,
  and desafio-musical writes a high-score file from it.

## Open

### `set_current_voice(0)` silenced a voice: voice 0 was the built-in fallback
- **Fixed 31 December 2026**, branch `fix/tts-voice-zero`.
- Reported from a converted game: one `tts_voice`, `speak` is heard, `set_current_voice(0)` returns true, and
  every `speak()` afterwards returns true and is never heard. `set_current_voice` is registered as an alias of
  `tts_voice::set_voice`.
- The decisive measurement, made on a machine with no audio device: index 1 spoke, index 0 did not, and a brand
  new `tts_voice` that set index 0 was silent too, with `get_voice_count()` reporting 2. A queued sound that
  never drains would have failed index 1 the same way, so playback was never the cause.
- Cause: `tts_voice::refresh()` appended each engine's voices in registration order, and the built-in fallback
  engine is registered before the platform engine, so **voice 0 was the fallback**. The fallback renders to PCM
  through the sound system, and a machine with no audio device never plays it: silence. On a machine with
  speech of its own the same call gave the robotic voice instead of the system one. `refresh()` already avoided
  selecting the fallback at construction, in its own words "at all costs", so a voice list that put it first
  contradicted the rest of the function.
- Fix: the fallback's voices come last in the list, so voice 0 is a real system voice wherever one exists and
  the fallback stays as the last resort for a machine with no other speech. `set_voice` also now returns what
  the engine answered instead of returning true regardless, so a switch the engine refuses says so.
- Guarded by `test/case/tts_set_current_voice.nvgt`: with more than one voice, voice 0 must not be the
  fallback, and switching to index 0 must leave a voice that still speaks.
- Ruled out on the way, and worth keeping in the record because it is an attractive hypothesis: the deviceless
  CI runner. The box that reproduced this has no audio device either - no `/dev/snd`, ALSA is a null sink - so
  the runner was not the difference. Index 1 versus index 0 was.
- **Verified on 31 December 2026** against a build of `6f9b54ab` on the reproducing box: the repro that spoke
  one line of three now speaks all three, and death-match's silence is gone with the game's original code
  restored, so the engine fix is doing the work and the port-side workaround is redundant.
- **Revised 31 December 2026, same day, after a regression probe:** the fallback is not listed beside real voices
  at all. It appears only when no real voice matches - a machine with no speech of its own, or a language filter
  that leaves nothing. Listing it last still left it selectable, and a voice index is something games save to a
  config file, so a saved `1` that used to mean the real voice would have started meaning the fallback: silent on
  a machine with no audio device, and the robotic voice on one with speakers. A list of real voices only has no
  such trap - an index past the end is refused by `set_voice`, so the voice stays where it was instead of moving
  to something nobody can hear.

### Auto-speak-first in the BGT dynamic menu waits forever for speech to finish
- **Open, unproven, 31 December 2026.** `bgt_dynamic_menu.nvgt` speaks its first item only once
  `internal_tts.speaking == false` after the intro. For a PCM voice that flag clears when the sound ends, which
  needs an audio device; for the speech dispatcher engine `is_speaking()` is hardcoded false, so the gate opens
  at once.
- Reported as possibly changed by the voice reordering above: a menu announced its title but not its first item
  on a build of `8d6cb61a`, where the 15 December build announced both. The reordering cannot change which
  engine is selected - `refresh()` searches the list for the non-fallback engine's current voice and finds it
  whatever the order - so the likely cause is the rig having no audio device rather than the change. It is
  recorded here rather than dismissed because a menu that does not speak its first item is a regression a blind
  player meets immediately, and because a gate that waits without a bound is fragile on its own terms.
- The probe that settles it, on both builds: `voice.voice`, `voice.voice_count`,
  `voice.get_voice_name(voice.voice)` and `voice.speaking` printed as the menu opens.
- **Further evidence, 1 January 2027 (inferred):** while adding the input box caption, a first version that read
  the `tts_voice` speaking state went permanently quiet on the device-less Windows runner after an earlier test
  had spoken - the same stuck state this entry describes, seen from the other side. The caption code was changed
  so that a stuck voice cannot hold it quiet, which is a workaround in one caller and not a fix to
  `get_speaking()` itself.

### There is no global idle tick, so a game whose own loop blocks cannot service its network
- **Open, engine limitation, 2 January 2027.** Found in Street Fire Arena, where the online menu is meant to
  send a heartbeat every two seconds.
- The engine's event surface is input only: `on_characters`, `on_key_press`, `on_key_release`, `on_key_repeat`,
  `on_mouse_button_down`, `on_mouse_button_up`, `on_mouse_move`, `on_mouse_wheel`, and the four
  `on_touch_finger_*` events (`src/events.cpp`). Nothing there is time-based or per frame, so `wait()` with no
  input arriving dispatches nothing.
- There is no global tick, but a form's own loop is a loop: `form.nvgt` calls `background_callback(this)` at the
  top of every pass (`release/include/form.nvgt:646`), and `audioform_default_background_callback`
  (`form.nvgt:120`) is the global default every form picks up unless it sets its own. So code can run while a
  form waits for a key, once per pass, through that callback.
- Measured in Street Fire Arena with a heartbeat installed in that callback: the connection survived 45 seconds
  idle in the online menu, where it previously died at 15 to 19 seconds, login went through and the server
  logged no disconnect. No threads were used; the ENet host stayed on the main thread.
- The limitation that remains: a game whose own loop blocks somewhere other than a form's monitor, or that
  drives a menu whose monitor blocks without such a callback, has no way to keep servicing the host, because
  nothing outside an input event or a form pass runs. That is what a global `on_tick` would fix, and it is a
  feature rather than a compatibility fix, so it is a decision for Arvin and deliberately not added here.
- Threads are real and are **not** the answer, which is worth saying before someone spends a day on one. The
  engine has `thread_pool` with `async<T>`, `mutex`, `thread_event`, atomics, reader-writer locks,
  `thread_sleep`, `thread_yield`, `thread_is_main`, `thread_current_id`, and AngelScript coroutines for scripts.
  But this engine's network is ENet serviced by `network::request(timeout)` (`src/network.cpp:111`): the host is
  serviced there, packets leave when it is serviced or flushed, and an ENet host is not safe to service from two
  threads at once. A worker thread calling `send()` hands ENet a packet that nothing transmits until the main
  thread services the host again, and two threads servicing one host is a race.
- What a port should do instead: keep the host on the main thread and give the form a background callback, or
  own the loop yourself and call the form's `monitor()` once per pass so it does not block.
