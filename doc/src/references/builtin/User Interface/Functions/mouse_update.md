# mouse_update

Updates `MOUSE_X`, `MOUSE_Y` and `MOUSE_Z` with the distance the mouse has moved and the wheel has scrolled
since the previous call, then resets those accumulators.

* `bool mouse_update();`

## Returns:
`true`. The answer is whether the call succeeded, not whether the mouse moved: a mouse that is standing still
is a successful call and still returns `true`.

## Remarks:
Call this once per iteration of your game loop, after `wait()`, and then read `MOUSE_X`, `MOUSE_Y` and
`MOUSE_Z`. Calling it more than once per iteration splits the movement between the calls, so the later calls
see smaller values. `MOUSE_ABSOLUTE_X`, `MOUSE_ABSOLUTE_Y` and `MOUSE_ABSOLUTE_Z` do not depend on this call at
all; they are updated as input arrives.

BGT's `mouse_update()` returned `bool` as well, so a converted game that writes `if (mouse_update())` compiles
here unchanged. Two BGT behaviours around it are deliberately not reproduced: BGT acquired the mouse on the
first call and released it again if it was not called for a second, and its call could fail. This engine's
window owns the mouse through SDL, so there is nothing to acquire and nothing that can fail.

## Example:
```NVGT
void main() {
	show_window("Example");
	wait(50); // Give screen readers time to speak the window title.
	while (!key_pressed(KEY_ESCAPE)) {
		wait(5);
		if (mouse_update() and MOUSE_X > 0) screen_reader_output("moved right", true);
	}
}
```
