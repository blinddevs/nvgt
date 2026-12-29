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
