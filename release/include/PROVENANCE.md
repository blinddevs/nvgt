# Where the community include packs came from

NVGT's own include folder is Sam Tupy's. The files listed here were added by this build from the
`nvgt-includes` collection, whose README gives its home as https://t.me/nvgtincludes. The archive
this build was taken from was received on 29 December 2026.

Every author header is left exactly as it was written, including its spelling and punctuation.
Nothing was tidied, stripped or merged. Where a file states no author, this list says so; where it
states no terms, this list says that too. A statement of terms is quoted as written.

## Files added, by pack

**buffer** — `buffer.nvgt`. Author: none stated. Terms: none stated. It includes `speech.nvgt`,
`form.nvgt`, `sound_pool.nvgt` and `hip.nvgt`; `sound_pool.nvgt` is the engine's own copy, not the
one that travelled with this pack (see the note at the end).

**custom menu** — `custom_menu.nvgt`. Author: stated in the file as "By Harry Min Khant". Terms:
none stated. Its own test files say "Author : Harry Min Khant.".

**dialog** — `dlg.nvgt` and `dlgplayer.nvgt`. Author: none stated. Terms: none stated.

**downloader** — `downloader.nvgt`. Author: none stated. Terms: none stated. It carries a
`#pragma plugin nvgt_curl` line, so a project using it needs that plugin, which this build ships
in its lib folder.

**email checker** — `email_checker.nvgt`. Author: stated in the file as "created by abdallah
hayder". Terms, quoted exactly: "You are free to use it in your game".

**HIP, the Helpful Includes pack** — `hip.nvgt`. Author: stated in the file as "Helpful Includes
pack (HIP),. by: Harry Min Khant!". Terms: none stated; the file describes the pack as published
for people to use but names no licence.

**inventory** — `inventory.nvgt`. Author: none stated. Terms: none stated.

**multiversion** — `multiversion.nvgt`. Author: none stated. Terms: none stated.

**savedata** — `savedata.nvgt`. Author: none stated. Terms: none stated.

**script detect** — `script_detect.nvgt`. Author: none stated. Terms: none stated.

**speedstop** — `speedstop.nvgt`. Author: none stated. Terms: none stated.

**text input** — `text_input.nvgt` and `key_hold.nvgt`. Author: none stated. Terms: none stated.

**translator** — `translator.nvgt`. Author: none stated. Terms: none stated.

## What was left out, and why

**Duplicate copies of HIP.** Four packs carried their own `hip.nvgt`, with four different
contents: buffer 15,200 bytes, custom menu 15,559, general 16,154, translator 14,844. The copy
from `general` was kept because it declares the same 33 functions as every other copy plus three
more (`get_a_or_an`, `get_modified_time`, `get_time_in_format`), so it serves all four packs. The
other three copies were dropped rather than shipped under different names, because four files
declaring the same functions cannot be included together.

**Duplicate copies of key_hold.** Three packs carried `key_hold.nvgt` and all three are byte for
byte identical. One copy is shipped.

**sound_pool from the buffer pack.** The buffer pack carries its own `sound_pool.nvgt`
(31,318 bytes) under the same name as the engine's copy (32,849 bytes). Both descend from
Blastbay Studios' original, which the file itself states as "Copyright (C) 2010-2014 Blastbay
Studios, zlib like license", and they declare the same 45 methods. The engine's copy is the
maintained one, so the pack's copy was left out and `buffer.nvgt` resolves to the engine's.

**Test files.** Each pack's `test.nvgt` and any `tests/` folder were left out. They are
demonstrations rather than libraries, and several of them define their own `main()`.
