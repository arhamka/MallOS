# MallProto v1

Transport is a pinned mutual TLS 1.2 connection to 10.77.0.1 port 8443.
No plaintext detection or downgrade. Each endpoint starts an independent
sequence at 1 and increments once per frame. Integers are little endian.
The 24-byte header is payload length (u32), version 1 (u16), type (u16),
stream sequence (u64) and request correlation ID (u64). Only unsolicited
EVENT may omit correlation. Responses echo the request ID. Stream sequence
is distinct from the persistent server event number.

Payload is an exact prefix of the following layout. Four u32 fields
hold operation, status, target and value. Two u64 fields hold event
cursor and UTC timestamp. Next are 32 opaque session bytes, a 32-byte
name, a 64-byte secret and 96 bytes of detail. Text is printable ASCII,
NUL terminated and zero padded. Unused fields are zero on send.
A frame is at most 280 bytes with header. See user/proto.h for constants.

| ID | Type | Bytes | Purpose |
|---|---|---|---|
|1|HELLO|16|Bind the connection to the TLS peer|
|2|AUTH|160|User sign-in|
|3|HEARTBEAT|64|Presence and time sample|
|4|SUBSCRIBE|64|Authorized event interest|
|5|EVENT|256|Server event|
|6|SYNC_REQ|64|Last known event number|
|7|SYNC_RESP|256|Catch-up or snapshot|
|8|COMMAND|160|Session or administrative request|
|9|RESULT|64|Operation outcome|
|10|QUERY|64|Authorized read|
|11|RESPONSE|256|Read result|
|12|ACK|64|Confirmation|
|13|ERROR|64|Failure code|

Malformed headers, unsupported versions, invalid lengths, unknown types,
noncanonical strings and duplicate or skipped sequences are fatal to the
stream. The reader buffers fragments and consumes exactly one message
from a coalesced batch at a time. HELLO precedes AUTH. Only heartbeat
and authentication are valid between identification and user login.
Other requests require server-side session and permission checks. The
status enum distinguishes malformed input, invalid state, unauthenticated,
forbidden, unsupported, repeated, login failure, lockout, expiration,
enrollment failure, conflict and unavailable service.

GET_STATUS returns server-derived role, shop, sequence and time.
GET_PERMISSION takes the module index in value and shop ID in target.
VIEW_MODULE and EDIT_MODULE check access before responding unsupported
for future modules. LOGIN returns a new session and server role in
RESULT. Every protected request must supply that session. LOGOUT revokes
it. See [management fields](SECURITY.md) and user/permissions.h.

HEARTBEAT returns a UTC sample and the count received on the current
connection. The configured interval is two seconds. More than two missed
intervals marks the connection stale, more than six drops it and clears
the session. A closed transport is offline immediately. The registry
tracks the latest sample in memory and checkpoints at one-minute
intervals while connected. A returning node must perform TLS, HELLO and
AUTH again to access any protected data.

### Event delivery and sync

After LOGIN the result cursor is the committed sign-in sequence.
SUBSCRIBE and SYNC_REQ carry the session, a scope (value 0 for own
station and account, 1 for administrators across stations) and an
exclusive cursor in after. Clients repeat SYNC_REQ using SYNC_RESP.after
until CAUGHT_UP then SUBSCRIBE from that cursor. Publication rechecks
visibility. Each EVENT carries action, result, source station, actor,
sequence, UTC seconds and a server-generated description. Skip already
applied sequences. Gaps include private entries and housekeeping.
Beyond the last 256 summaries SNAPSHOT returns the current station,
role, UTC and cursor. This resets the live view. Older history is
available separately to authorized auditors. SESSION_END invalidates
the active view. A new connection always requires authentication.
