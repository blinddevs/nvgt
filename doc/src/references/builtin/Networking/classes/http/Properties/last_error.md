# last_error
The reason the last request failed, or an empty string if it did not fail.

`const string http::last_error;`

## Remarks:
This is filled in when a request could not be completed at all, such as when the host name can't be resolved, the connection is refused or times out, or a certificate is refused because it is expired, self signed, issued for another host or signed by an authority the machine does not trust. It holds the message the network stack gave for the failure, for example a certificate verification error, and it is cleared when the next request starts.

A request that reached a server and received a response does not set this, even if the response is an error such as 404; check status_code for that. Because url_get() and url_post() create an http object of their own, a failure through those functions appears as an empty body with a status_code of 0 and no message.
