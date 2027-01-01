# Defects only a player finds

A compile sweep cannot find these. They are not missing names, not build failures and not type errors: every
port that has one compiles clean and then does the wrong thing the moment a person sits in front of it.

The rule for an entry here: a player meets it within seconds of launching, and no automated pass in this
repository would have caught it.

## The dynamic menu ignores enter until an arrow has been pressed

Fixed 1 January 2027 in `release/include/bgt_dynamic_menu.nvgt`.

`run()` opens the menu at position 0, which means nothing is selected yet, and enter was gated on
`menu_position != 0`. A player who launched a game, heard the welcome and pressed enter, the key the game's
own text tells them to press, got no response at all, and pressing it again got the same nothing until they
had touched an arrow key.

Enter on position 0 now chooses the first item. The start position is unchanged, and so is what the menu
announces when it opens, so no game says anything different than it did before; the key now does what the
text already promised.

Why no automated pass found it: the engine has no key injection, so no CI case can press enter on a running
menu, and `run_extended` blocks until a key arrives. The proof is `test/interact/dynamic_menu_enter_on_open.nvgt`,
played with a keyboard, and a port launched on the fixed build with enter as the first key.

### This fix does not reach the corpus yet

The engine's copy is right now, and every future conversion gets the right behaviour from it. No port in the
tree includes it: in the tree measured on 1 January 2027, 118 of the 340 port directories define their own
`dynamic_menu` class, 91 of them at `includes/classes/dynamic_menu.nvgt`, and none includes
`bgt_dynamic_menu.nvgt`. The lane counts 236 of 371 over its fuller tree. So a port keeps the dead enter until
its own copy is changed, which is the lane's scripted sweep, not this commit.
