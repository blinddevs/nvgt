# Notes for whoever works on this repository next

Short, earned rules. Each one cost something to learn, and each is here because it was got wrong at least
once. Add to this file rather than to a commit message nobody will read again.

## A passing count is only evidence when you can name what the case asserted

Three times in one night, something reported success without checking whether the thing had happened:

- The Linux test step was marked `continue-on-error`, so a suite that crashed the runner still showed a
  green step. The log said "Aborted (core dumped)" and the check run said success.
- The Linux build job uploaded an artifact whose build step had been skipped, because package and upload
  were both `if: always()`. A green upload with an empty tarball in it.
- `test_speak_to_file` called `speak_to_file` on the default voice, got false, printed a line and returned.
  The runner counts a case that returns without throwing as passed, so it sat inside the passing count for
  its whole life while asserting nothing at all.

The rule: when a case can return early, either make the early return a skip with a message that says what
was missing, or make it throw. Returning quietly is how a test becomes decoration. The same goes for
workflow steps: a step whose command cannot fail is not a check, and a step that is allowed to fail is not a
gate.

## Ask the thing that can do the job, and say what you asked

`test_speak_to_file` failed on every platform because the default voice on a Linux runner comes from
speech-dispatcher, which plays through its own daemon and reports it cannot generate PCM at all. The
engine's own fallback synthesiser generates 125 KB of PCM on the same machine. The case now tries the
default voice, falls back to the synthesiser that can generate PCM, and asserts the wav it produces.

Before widening a skip, check whether the capability exists somewhere else in the engine. And when a case
does skip, the message should name what was tried and what each attempt said, not just that it did not work.

## A test that can kill the runner reports nothing

`test_null_index_reports_error` used to compile a crashing snippet in the runner's own process. On a
compiler without the fix that took the whole suite down: no case name, no summary, just a crash code, and
on Linux a green step because of the point above. It now writes the snippet to `tmp/` and runs the compiler
as a subprocess, asserting on its exit code and its own message. A crash then fails one case, by name, with
the compiler's death in the message, and the rest of the suite still runs.

## What CI builds is part of what CI tests

The null-index fix lives in `vcpkg/ports/angelscript/fix-null-index-crash.patch`, which only applies when
angelscript is built from source. The build-check workflows downloaded the prebuilt dependency package, so
they tested a compiler that could not pass the test for that fix, and the gate was red for a reason nobody
could see from the failure. Both workflows now build the dependencies from this repository's ports, cached
on the ports hash, the same way `release.yml` does.

## Numbers need a reference point

A count measured against a stale git ref is not a count. `git fetch <url>` updates `FETCH_HEAD` and leaves
`refs/remotes/origin/main` alone, so "123 commits ahead" was measured against a ref hours out of date.
Refresh the ref, and when reporting a count say what it was measured against.

## Two environment things that look like source errors and are not

Found by building real projects from an archive rather than from our own ports:

- Four projects need `scripting.allow_multiline_strings=1` in their settings, or the compile stops with
  "Multiline strings are not allowed in this application". The setting is per application, not per script,
  so a project that came from BGT with multi-line strings needs it in its own settings file.
- Four projects need `LD_LIBRARY_PATH` pointing at the built libraries plus `nvgt_extra` built, or they fail
  with "failed to load plugin". The plugins are shared objects the engine dlopens at run time, so a build
  without them present fails at load and reads like a source problem.

Both are worth checking before rewriting anyone's code.

## A project that carries its own bgt_compat.nvgt is a packaging problem

Old BGT projects often ship their own copy of `bgt_compat.nvgt`, and that copy declares things the engine
now provides itself: `pi` as a global, `joystick` as a class. The compile then fails inside the project's
own copy with "Name conflict. 'joystick' is an extended data type" or the pi conflict above, which reads
like the project's source is wrong.

The rule is at intake, not in the engine and not in a note to the next reader: when a project is brought in,
replace or drop its bundled `bgt_compat.nvgt` and use ours. The conversion pipeline already knows which
files it copies, so it can spot a bundled copy by name and leave it out. Renaming the engine's `joystick`
to dodge this would change the meaning of every script that already uses it, and documenting it alone
leaves a common case broken.

## A case that fails for the wrong reason hides the next problem

`test/case/pack_type.nvgt` first asserted that `#include "legacy_sound_pool.nvgt"` compiles. It does not, and
not because of pack: the include calls `sound::set_position`, `sound::set_fx` and `sound::push_memory`, which
this engine no longer registers. That assertion would have gone red on the first CI run for a reason the branch
was not about, and the red would have been read as "the pack alias is broken" when the alias works.

So the case asserts the part the branch owns: the pack surface the include needs (construct `pack`, call the
two methods BGT calls, hand it to `sound::load`). The include's own breakage is written down in
`legacy-sound-plugin-reconciliation.md` with the exact lines and symbols, and it needs its own fix.

The general shape: when a case covers more than the change under test, its first red says nothing about the
change. Keep the assertion inside the change's edge, and record what lies outside it where the next person
will look.
