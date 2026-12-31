# The include folder

This folder ships with NVGT. The compiler adds it to the include path, so any script can use
`#include "name.nvgt"` and get the file here without writing a path.

**The one trap worth knowing before adding anything:** `speech.nvgt` includes `form.nvgt` on
line 13, so a script that includes speech drags the whole legacy form library in with it. A
library added here must not include `speech.nvgt` or `form.nvgt` unless it genuinely needs
them, and one that does need them should say so at the top of the file rather than pulling
them in silently.

Two rules for adding a library:

* Use a file name no other file here already uses. Two files with the same name mean the first
  one found wins, and which one that is depends on the search order, not on intent.
* Do not edit an existing file to add a library. A new file ships automatically and leaves
  upstream's files untouched, which keeps merges from the real NVGT clean.

## Files here that are not part of upstream NVGT

The community include packs and their provenance are listed in `PROVENANCE.md`. Each entry
records where the file came from, who wrote it as far as the source says, and what terms it
states, or that it states none.
