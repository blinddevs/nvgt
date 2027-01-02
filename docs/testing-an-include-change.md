# Testing a change to one of the engine's shipped includes

An include file that ships with the engine is read from the engine's own `include` directory, which sits next
to the `nvgt` binary. That directory is the first entry in the search path, added before anything else
(`g_IncludeDirs` in `src/nvgt.cpp`), so a modified copy somewhere else does not replace it.

Two things that do not work, both of which cost somebody an hour on 2 January 2027:

- An environment variable named `INCLUDE`. The engine does not read one. The only ways to change the search
  path are the `-I` / `--include-directory` command line option and the include directory the binary finds for
  itself.
- `-I` / `--include-directory` pointing at a patched copy of the include tree. It adds a directory to the end of
  the search path, so it cannot shadow a file the engine already ships: `#include "bgt_compat.nvgt"` still
  finds the engine's copy first.

What works: copy the whole engine directory, including `lib`, and run that copy's `nvgt`. Then edit
`<copy>/include/<file>` and compile with `<copy>/nvgt`. Or edit the shipped file in place in the tree you are
testing, which is fine on a scratch copy of a build and is what a build from source gives you anyway.

A note on measuring a change to the BGT compatibility includes: a port that vendors its own copy of
`bgt_compat.nvgt` shadows the engine's copy completely, so editing the engine's file changes nothing for that
port. Check which file the port actually reads before concluding that a change had no effect.
