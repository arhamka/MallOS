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

## Event delivery and sync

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

## Operation and error values

| Op | Family | Request or meaning |
|---|---|---|
| 1 LOGIN | AUTH | Name and secret. Result returns role in value, shop in target, new session bytes, cursor and UTC |
| 2 LOGOUT | COMMAND | End current user session |
| 3 GET_STATUS | QUERY | Read role, scope, UTC and event sequence |
| 4 GET_AUDIT | QUERY | Read one [redacted audit summary](DATABASE.md#audit-reads-and-authorization) by sequence |
| 5 SET_ACCOUNT | COMMAND | Admin confirmation, role, enabled flag and shop |
| 6 SET_ENROLLMENT | COMMAND | Admin confirmation, station ID and enabled flag |
| 7 VIEW_MODULE | QUERY | Protected future operation |
| 8 EDIT_MODULE | COMMAND | Protected future operation |
| 9 GET_PERMISSION | QUERY | Read effective module access |
| 10 APPLY_VERIFIER | COMMAND | Confirm administrator password and apply a [host-staged verifier](SECURITY.md#development-password-rotation) for the target user. Name is confirm, secret is the current password, value and after are zero |
| 1000 SNAPSHOT | SYNC_RESP or EVENT | Replace stale cache with current station state |
| 1001 CAUGHT_UP | SYNC_RESP | No later visible item |
| 1002 SESSION_END | EVENT | EXPIRED for timeout, NO_AUTH for account change |

Status codes in order from zero are SUCCESS, BAD_FRAME, BAD_STATE,
NO_AUTH, FORBIDDEN, UNSUPPORTED, REPEATED, LOGIN_FAILED, LOCKED,
EXPIRED, UNENROLLED, CONFLICT and UNAVAILABLE. A fatal framing error
closes the stream without attempting to resynchronize or echo input.
A new stream starts with HELLO naming the certificate-bound station
in target. Client correlations are positive and strictly increasing.
The server serializes replies in request order and uses zero correlation
for unsolicited events. No automatic retry of a mutation is supported.

Event and audit action IDs follow user/db.h in order from 1. They are
CONFIGURED, ACCOUNT, ENROLLED, REVOKED, STARTED, ONLINE_EVENT,
OFFLINE_EVENT, SIGNED_IN, FAILED_LOGIN, SIGNED_OUT, REFUSED,
TIMED_OUT_EVENT, LOST, SEEN, INVALID_PEER, AUDIT_READ and SESSION_REVOKED.
SEEN and AUDIT_READ are journal-only actions.

## M5 operations

Core answers an authenticated QUERY with DATA_PAGE (type 14, 256
bytes). The final 192 bytes are binary instead of canonical strings.
All earlier type lengths and sequence checks remain in force. Requests
20 GET_PLAN, 21 GET_DEVICES and 22 GET_HISTORY take the preceding
index in target, initially zero, and zero value, status, time and
after. The response echoes op. Value counts up to four packed rows.
Target is the next cursor or zero at end. After is the commit watermark.
GET_DEVICES status reports online workstations. The structs in mall.h
define the wire layout. Filtered pages contain no hidden records.
WATCH (23) takes a camera ID or zero to end a view. While subscribed
the viewer pulls the latest 192-byte image, timestamped at Core receipt.
An unavailable frame has length zero. Each new view appends VIEWED.

COMMAND operations 24 SET_LOCK, 25 ACK_FAULT and 26 CLOSE_FAULT require
target anchor, current state version in after, name confirm and a
zero-padded empty secret. Value is 1 to lock, 0 otherwise. A successful
RESULT means accepted. REQUESTED commits before sending. Its sequence
is the command ID. OUTCOME follows the matching report or timeout.
Replay of an old version cannot execute the command again. Events
20 through 25 identify their device in target and invalidate cached
state. Camera pixels never enter the event or audit history.

SUBSCRIBE ACK value 1 selects the operational workspace. Zero retains
the legacy landing screen. For WATCH only, value is a slot number 0–3.
The reply returns that slot in status. The client schedules these
bounded pulls round-robin and invalidates unavailable or stale pictures.
SET_DEVICE (27) is a confirmed COMMAND with value 1 to suspend or
0 to resume a registered anchor. Only the System Administrator may
apply this policy. Busy or faulted targets cannot be suspended.

## M6 energy adapter

Field v1 carries instantaneous watts in bits. The first eight image
bytes contain a little-endian source epoch and elapsed milliseconds,
then zero padding. The simulator advances the epoch on reset or timer
wrap. Sequence, MAC and challenge validation precede integration.
Values above 100000 W (including negative signed readings) are
rejected. Three consecutive samples at the same severity change
warning, abnormal or normal state. Invalid telemetry raises a separate
fault. Action 21 opens a case. Later state changes reuse that incident
until operator resolution. State levels 0–3 are normal, high, abnormal
and invalid. Severity and location are derived from the cause and plan.

Authenticated QUERY GET_ENERGY (28) returns DATA_PAGE with eight
readings in ascending meter ID order. Target zero requests live
measurements and returns the latest bucket ID. A positive target
requests that absolute bucket and returns the previous retained ID
or zero. Expired or future windows return CONFLICT. Status is the
eight-bit availability mask, timestamp is UTC and after is the audit
watermark. Other parameters are zero. A reading contains two u64
watt-ms counters (cumulative and interval), u32 watts and u32 peak.
Only Administrator, Manager and Facilities can query common loads.
No shop meters are provided. The device connection uses the existing
authenticated isolated simulator protocol. Modbus TCP is not implemented.

## M6 controller operations

Authenticated COMMAND 29 (SET_LIGHT) takes 0 for off, 1 through 100
for the on level. Presets are ordinary level commands. ANNOUNCE (30)
takes one of five fictional template IDs. Target is one operable
anchor. Use the device version in after, name "confirm", empty secret
and zero unused fields. RESULT means queued. The device snapshot
distinguishes pending, confirmed, rejected and uncertain. A confirmed
PA start is followed by telemetry for template ID plus 8 during
playback and zero on completion. There is no audio path.

SET_TIMER (31) uses the light as schedule ID and the timer version
in after. Status and timestamp are the start and end seconds of the
UTC day. Value contains brightness in bits 0–7, a Sunday-first day
mask in bits 8–14 and enable in bit 15. RESUME_TIMER (33) releases
manual hold. GET_TIMERS (32) pages through four schedules per reply
using target 0 then 4. Times last and next are UTC epoch seconds or
zero when absent. RUN_TIMER (34) is internal. Security can operate PA
but cannot query lighting. Management can operate PA and read lights.
Facilities can operate lights and read PA. Administrators can operate
both. Tenants receive neither.

### Shop pages

GET_SHOPS (35) takes the previous place cursor in target, initially
zero. A DATA_PAGE contains up to three 64-byte listings, the next
cursor or zero and the audit watermark. Join the ID to GET_PLAN for
the public geometry, category, name and unit. The contact is public.
Only management and the assigned tenant receive the first active
tenant account ID. Zero also covers unavailable associations.

EDIT_SHOP (36) takes the place ID, expected version in after, "confirm"
in name, public contact in the command text field and operating flag
in value. Status and timestamp are opening and closing minutes of the
local business day, from 0 through 1440 with closing after opening.
A tenant may only change their own contact. Manager and Administrator
can also change hours and status. SHOP_EDIT (32) persists the listing
and publishes its place ID without the editor's account ID.

### Private tenant inventory

The active unit comes from the enabled authenticated tenant account.
For GET_PRODUCTS (37) and GET_MOVES (38), target must equal that unit
and value is a zero-based cursor. Each DATA_PAGE echoes the authorized
unit in status, count in value, continuation cursor in target or zero
at the end, and the current audit sequence in after. Products are two
96-byte rows in ID order. Movements are six 32-byte rows newest first.
A refresh restarts from zero. Each record carries its own version.

CREATE_PRODUCT (39) takes the authorized unit as target and opening
quantity in value. EDIT_PRODUCT (40) takes product ID, expected version
in after and zero value. Both send category in status, SKU and product
title in the two command text fields, and packed threshold (upper 32)
and price in PKR minor units (lower 32) in timestamp. Use printable
ASCII titles up to 31 characters and uppercase alphanumeric SKUs up to
15 with optional interior hyphens. Prices range from 1 to 99999999
paisa. Stock and thresholds range from 0 to 1000000.

ADD_STOCK (41) and REMOVE_STOCK (42) require positive magnitude in
value. ARCHIVE_PRODUCT (43) requires zero quantity and zero value.
All three require product ID, expected version, name "confirm" and
zero unused fields. Mutations return product ID and committed version.
Refresh after conflicts. Event actions 33 through 37 contain the
product ID and transition code (0 unchanged, 1 low, 2 empty, 3 cleared).
No product data is included in public directory or audit responses.

### Operations history

SUBSCRIBE ACK now uses status 1 to advertise the extended catalog.
GET_ACTIVITY (44) pages through the newest 256 retained operational
events by descending sequence. Target zero starts a read. Use the last
returned sequence as the exclusive upper bound until the next cursor
is zero. DATA_PAGE holds up to six 32-byte rows. Status 1 signals
index wrap. Core reconstructs this index from the durable log on boot.
It contains presence changes, device state, commands, schedules and
incident transitions. It excludes inventory, directory, credentials
and account changes. Administrator and Manager can read all indexed
rows. Security sees cameras, doors and PA. Facilities sees lights,
meters and PA. Tenants use their private product and movement pages.

### Administrator directory

GET_MEMBERS (45) accepts a target cursor into the account and station
slots, starting at zero. DATA_PAGE returns up to three 64-byte member
records, a count in value and the next cursor in target (zero at EOF).
Core builds each record from an allowlist of names, IDs, roles, unit
assignments, enablement, presence or lock status and timestamps.
Verifier material and enrollment keys never enter these pages. Only an
administrator session can read them. Writes continue through SET_ACCOUNT
and SET_ENROLLMENT with fresh administrator password verification.

## M7 synthetic frame export

COMMAND 46 uses target camera ID, after equal to the current state
version and a zero-padded confirm in name. All remaining non-session
fields are zero. Core checks EXPORT on CCTV and the current slot 0
subscription. A stale version conflicts. No frame is written for a
lost signal or a gateway failure. The latest available frame may differ
from the one on screen when the request began. RESULT is sent only
after a successful MallFS write and close. The existing WATCH operation
23 still audits each new tile selection separately.
