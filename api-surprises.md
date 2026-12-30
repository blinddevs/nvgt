# Engine behaviour that is surprising enough to be worth reconsidering

Each entry is a behaviour that works as written, is defended by the code, and still catches people out.
They are recorded rather than changed: a change here alters what existing programs see, so it needs a
decision, not a tidy-up. Tests may document a surprise; a test must not hide one.

## Reading http_request.host before it is set throws

`http_request.host` is a reference into the request's header collection, so on a request that has no
Host header yet, reading it raises "Not found: Host" rather than returning an empty string. The same
goes for the other header-backed properties built the same way.

Why it is defensible: a missing header and an empty header are different things, and the reference
cannot be returned for one that does not exist.

Why it is surprising: the natural question "has this request got a host yet?" cannot be asked. A caller
has to wrap the read in try/catch or know the order the headers are filled in. An `is_empty`-style
accessor, or a getter that returns a value rather than a reference, would answer it without losing the
distinction.

Recorded while promoting `test/case/http_lowlevel.nvgt`, which now sets the host before reading it back
and says why in a comment.

## get_peer_address returns the address with a port, not the host alone

`network::get_peer_address(peer_id)` (src/network.cpp line 148) calls `enet_address_get_host_ip()`,
which reads as though it fills in the host address alone, and returns whatever that call leaves in its
buffer. Measured on a live loopback connection, the raw return value is "127.0.0.1:45987", fifteen
characters, address and ephemeral port together. Nothing in the test appends the port; that is what the
function returns.

So the disagreement is not in the engine's formatting, which formats nothing, but in what this ENet
build's `enet_address_get_host_ip` writes. Either the dependency has been changed from upstream, or the
name has never matched the behaviour. It is recorded here rather than papered over.

What that means for callers: do not assume the string is a bare address. It can be split on the last
colon, or treated as a host prefix, but code that compares it to an address will be wrong.

`test/case/network_client.nvgt` asserts that the value starts with "127.0.0.1" for that reason, with the
measurement in its comment.

## get_peer_address can read one byte past a full 32-byte buffer

Same function: it makes a `std::string tmp(32, '\0')`, passes its data to `enet_address_get_host_ip`,
then trims with `strlen(&tmp[0])`. If the address string ever exactly fills the 32 bytes with no
terminating NUL, `strlen` walks past the end of the buffer.

Not reachable through ordinary use, since an address that long is not a real one, but it is a
read-past-the-end guarded only by an assumption about the dependency's output length. The fix is a
buffer one byte longer than the limit passed in, or `strnlen` against the same limit, and it costs
nothing.

## get_sound_output_devices throws when there is no device

Asking for the device list is also the call that initialises the sound engine, and when no output device
can be opened it throws ("failed to initialize sound engine device -401", with SOUNDSYSTEM_LAST_ERROR set
to -401, "Failed to open backend device") instead of returning an empty list. The graceful empty-list path
in that function only runs when initialisation fails in some other way.

Why it is defensible: the function cannot list devices it could not initialise for.

Why it is surprising: "which devices are there?" is a question a program should be able to ask on a
machine with none, and the answer arrives as an exception that has to be caught and inspected. Returning
an empty array, and leaving the reason in SOUNDSYSTEM_LAST_ERROR, would answer it without losing anything.

Candidate for a change, not changed here: it alters what existing programs see. Recorded while making the
suite's device-dependent cases skip on a detected capability (`test/tests.nvgt`, `audio_device_available`),
which is why that probe has to catch and check the code rather than read an empty list.

## There is no sound device enumeration

This one is a gap rather than a behaviour: the engine has no call that returns the list of output or input
devices, so a program cannot ask what devices exist. `get_sound_output_devices` reads like that call and is
not it, because it initialises the engine first and throws on a machine with no device (previous entry).

What that costs: BGT's `open_sound_device`, `close_sound_device` and `list_sound_devices` have nothing
underneath them in NVGT, so a port that enumerates devices stops at the first of the three and cannot be
converted into a different enumeration, because there is none. The ported-games collection records that in
`KNOWN-FAILURES.txt` for bluesky, the first folder to prove it; beyond-the-bullet reaches the same wall
behind a different first error.

Why it is worth fixing: "which devices are there?" is a question a program should be able to ask, and on a
machine with none the honest answer is an empty list. A device enumeration call that lists devices without
initialising an engine, leaving any failure in `SOUNDSYSTEM_LAST_ERROR`, would answer it, would give those
BGT ports something to sit on, and would let this suite decide whether to skip a device case by reading a
list rather than by catching a throw.

## BGT's tone_synth takes frequencies as text, and can take several at once

BGT's signature is `bool freq_ms(string& in, double& in)`; NVGT's is `bool freq_ms(double freq, int ms)`. So a BGT
program passes the frequency as a string, and it can pass several of them in one call, separated by commas. NVGT
takes one number and hands it straight to the tone generator, so a multi-tone call has nowhere to go.

Why it is surprising: it looks like a type difference and is really a feature difference. The converter can unwrap a
stringified single number exactly (`("" + 440)` becomes `440`), which is why most ports never notice; a real
concatenation of several frequencies is left alone and reported, and then does not compile.

Where it shows: beatstar-pro-1-3 builds a `string freqs` at includes/classes/soundtrack.nvgt:20-44 by appending note
frequencies with ", " between them, and passes it to `synth.freq_ms(freqs, 180.0)` at :344 and :360.

Not implemented, on purpose: one game needs it, and the honest fix for that game is to change how its frequency
string is built rather than to add a chord API to the engine. A second or third game needing it would earn the
implementation. Evidence for the two signatures is bgt-decomp-tools tests/test_tonvgt.py, class
StringifiedNumberTests, which states both side by side.

## Packet compression is negotiated at connect, and a mismatch fails silently

`network.packet_compression = true` calls `enet_host_compress_with_range_coder`, a host setting that ENet
negotiates per peer when the connection is established. Each side records the other end's compressor at
that moment, so both ends have to have it set before they connect.

Measured on a loopback pair in one process with a 3 KB payload:

- Enabled on the sending host after the connection, with the receiver never compressing: the payload never
  arrives. The receiver gets no event at all, not an empty message, so the only symptom is a timeout.
- Enabled on one host before connecting: the connection never completes. Twelve handshake attempts in a
  row timed out.
- Enabled on both hosts before connecting: it arrived every time, twelve out of twelve.

Why it is surprising: the setter returns void and there is no error anywhere, so a one-sided setup looks
like it works and simply loses data. A program that turns compression on partway through a session, which
is the obvious way to write it, loses messages with nothing to show for it.

Second, smaller surprise in the same place: `packet_compression = true` on a network object that has not
been set up yet does nothing and says nothing. The setter returns early when there is no host, so a program
can believe compression is on while it is off; the getter is the only way to find out.

Recorded while fixing `test/case/network_server.nvgt`, which had been turning compression on for the server
only, after the connection, and then asserting the payload arrived. It now sets both hosts before
connecting and sends a payload long enough to be worth compressing, so the case still tests compression
rather than riding under it.
