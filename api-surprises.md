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

`network::get_peer_address(peer_id)` is implemented with `enet_address_get_host_ip()`, which reads as
though it fills in the host address only. What it actually returns on a live loopback connection is
"127.0.0.1:50321", the address and the ephemeral port together.

This one is not settled, which is why no test asserts either form. If the pair is intended, the
function name and its documentation should say so; if the host alone is intended, the call is not doing
what the code around it says. Either answer is fine, but the source and the observed behaviour currently
disagree, so `test/case/network_client.nvgt` line 39 fails and is left failing rather than being written
to match whichever form this build happens to produce.
