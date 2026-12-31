# MallDB v1

The server owns /data/core on a MallFS v2 volume. VFS denies other
processes even read access, reserves creation for CAP_SERVER, denies
unlink and accepts writes only at EOF. A single writer publishes in
memory only after one successful SAVE. Each 256-byte record includes
its mutation and audit envelope. In addition to single records,
`commit_records` accepts batches of up to 16 distinct device transitions
or a validated state change and its matching outcome. A record never
crosses a filesystem block. A batch can span two blocks within one
journaled write. Database open scans 16 records per read and
validates schema, sequence, previous hash and current hash before use.
A failed mount or validation leaves the listener disabled.

Integers are little endian. Offsets 0 and 4 hold MLDB and version.
Offsets 8 and 16 hold a u64 sequence and UTC seconds. Six u32 words
at 24 encode action, actor, station, target, result and operation.
The 144-byte typed area at 48 is private. It holds configuration,
account or registry mutations. The last 64 bytes contain the previous
SHA-256 digest and SHA-256 over the preceding 224 bytes. The first
predecessor is zero. The event cursor is the persisted record sequence.
The in-memory history holds 256 summaries. Mutation bytes are excluded
from event and audit query results. A privileged party can rewrite
the chain or truncate a valid suffix. No independent anchor exists.

The schema allows 255 positive account IDs and 31 workstation IDs.
The automatically generated initial data contains six account rows.
The server first imports a private bootstrap file containing salted
Argon2id outputs, then explicitly provisioned station names and pins.
The first STARTED record seals initialization. Reboots reconstruct
state without the bootstrap file. New domains can add typed mutations
or separate files without adding filesystem nodes per product or
event. An otherwise empty pool holds at most 524,288 records. There is
no automatic deletion of audit history. Plan archival before exhaustion.

## Development account changes

A sealed database ignores edits to the initial handout and bootstrap.
The [offline update tool](../scripts/update_accounts.py) uses a staged
server and the regular append path for five ACCOUNT records under
operation 10. The old record prefix must match byte for byte before
publication. The launcher refuses a profile with an unfinished
publication. Each file replacement uses a same-filesystem rename.
A rerun completes outstanding replacements before rechecking the
current credentials. Publication is recoverable per profile, with
no distributed atomic commit across the two directories.

## Audit reads and authorization

QUERY GET_AUDIT uses the requested positive record number in after.
Only a current administrator can read it. The server opens a separate
read descriptor, checks digest and number, appends an AUDIT_READ entry
and sends a redacted RESPONSE using the event layout with target and
operation IDs separated by a slash in name. No query can write an entry.
The VFS rejects direct writes by other processes and unlink by anyone.
Authorization is encoded by action. REFUSED is an authorization denial,
FAILED_LOGIN and INVALID_PEER are identity failures, and completed
changes imply grant. Result records the operation status. Actor zero
means no authenticated user. Target zero indicates no known target.
TLS failures without a trusted peer have station zero. Secrets, salts
and password verifiers are excluded from the read interface.

Write failures leave committed in-memory state unchanged. Logins and
administrative changes then fail closed. Session invalidation still
clears live secrets even when its audit append cannot complete. There
is no persistent emergency reserve. A full volume requires offline
operator recovery and cannot accept a new STARTED record.

## M5 mall catalog

The optional Core-only MALL_CONFIG input uses the same private firmware
path and size checks as the account bootstrap. The trusted launcher
encodes the fictional Tideway Arcade with scripts/mall.py. A little
endian MALL header carries version 1 and the number of 48-byte rows
(up to 160). See user/mall.h. Rows contain twelve u16 values and a
24-byte terminated name. IDs are one-based, dense, parent before child.
A floor belongs to the single mall building. Plan units cover 700 by 400.
Zones reference a floor. Shops and anchors must lie inside their zone.
Shop units are unique and match the account shop number. Category IDs
1 to 5 denote fashion, home, gifts, technology and dining. The shop flag
is open. Cameras use adapter 1, ordinary doors adapter 2 and flag 1.
Flag 2 is reserved for a non-commandable protected door.

Core validates the entire input and existing assignments before import.
MallDB v1 retains all earlier bytes. PLACE_ADDED (18) stores one row per
checked append, operation 1. PLAN_READY (19) seals the count. Replay
validates the row relationships again. An interrupted import requires
the same prefix and resumes at the next missing ID. A sealed plan
can replay without firmware and refuses a changed manifest. New
categories can reference the existing IDs from independent typed records.
A different schema requires a new version and explicit migration.

### Device and incident history

Action 20 is a state change, 21 opens an incident, 22 acknowledges it,
23 resolves it, 24 requests a door change, 25 records its outcome, 26
audits a camera view and 27 changes an anchor's administrative policy.
The state payload in user/mall.h is 44 bytes. Version, incident and
request IDs refer to committed record sequences. Times are Core UTC
seconds. Each record preserves actor and station. The incident's device
ID joins to immutable location data. Acknowledgement and resolution
carry operator IDs. All historical records remain in the original
append-only log, including the separate transitions for one case.
The latest 64 resolutions are available to scoped workstation queries.

The 128 MiB maximum data pool also contains other files. Operators
must monitor free blocks and archive a stopped volume before exhaustion.
The system never rotates or truncates history. A failed append prevents
publication, and a failed device persistence operation stops gateway
processing. Recovery requires a fresh mount. Import is forward-only
for old binaries. Preserve a pre-upgrade snapshot if rollback is needed.

## M6 backup and migration procedure

Before a schema change, stop the selected deployment with `make stop`
or `make stop-five`. Wait for the launcher to release the profile lock.
Finish any pending account publication first. Back up the entire stopped
profile in a private directory outside Git. This includes every disk,
identity bundle, authority, account verifier and handout. Protect the
backup as private key material. Repeat with the other profile separately.

```sh
umask 077
profile=private
backup=$(mktemp -d "$HOME/mallos-backup.XXXXXXXX")
flock -n "$profile" cp -a --sparse=always "$profile" "$backup/" &&
    diff -qr "$profile" "$backup/$profile"
```

Keep the verified backup offline. Test upgrades on a second private copy
of that backup first. Retain the original node numbers and launch with
the matching station count. Before and after, use scripts/database.py
inspect() on the stopped Core disk to verify filesystem checksums, record
order and the hash chain. Compare the complete old byte prefix. Restart
the upgraded copy and check that registration records are not duplicated.
A pending filesystem journal requires guest recovery on a copy first.
Do not run an older binary against upgraded data. If migration fails,
preserve the failed copy and its logs, create another working copy from
the complete backup and run that with the matching M5 build. Never mix
generations of keys or disks, reissue identities or overwrite a newer
audit trail. Do not run two copies of a profile simultaneously.

## M6 plan schema 2

Tideway retains the schema 1 catalog at IDs 1–115 and the MallDB v1
envelope. Schema 2 adds eight ordinary common areas in floor order.
Each floor has a Crosswalk group and a South corridor group. In each
triple the first ID is the meter, then lighting and PA. The meter
IDs are 116, 119, 122, 125, 128, 131, 134 and 137. These are
disjoint loads with no parent total or shop meter. Adapters 3–5
correspond to kinds 7–9. Meters are read-only. Lighting and PA
default to ordinary simulated devices. Flag 2 is reserved for
non-commandable test fixtures.

The Core validates the entire input and existing prefix before
appending. Fresh groups first seal v1. AREA_ADDED (28) stores one
validated place with operation 2. AREAS_READY (29) seals 139 places.
Incomplete v2 import needs a matching manifest and resumes after the
last committed ID. A sealed v2 catalog rejects a v1 manifest. Do not
pass a migrated disk to a pre-M6 binary. Follow the offline backup
procedure before upgrading. A missing plan on a legacy network boot
does not request an upgrade.

### Energy history

A meter's category and unit slots store the two watt thresholds
(default 8500 and 12000), set by facilities(warning, abnormal) before
catalog sealing. They are not shop IDs. The only eight loads cover
common areas. Core holds the last valid instantaneous W per meter.
Given two accepted samples in the same source epoch, the previous
power times the elapsed source milliseconds is added to an unsigned
64-bit watt-millisecond total. Divide by 3,600,000,000 for kWh.
Duplicate or regressing times, a new epoch, reset, invalid watts or
a gap over 2000 ms cannot generate an estimated interval. No
consumption is invented during a reboot or a communication outage.

Every 5000 delivered guest ticks the server writes a 256-byte bucket
to /data/energy. Only Core may open this file. The v1 POW1 header
holds sequence, Core UTC and a bitmap of meters updated this window.
Each of eight 24-byte entries has lifetime total and interval delta
in watt-ms, latest W and peak W. Sixteen reserved bytes and a SHA-256
digest follow. The ring retains 360 ten-second windows (92160 bytes).
The current unflushed interval may be lost on abrupt shutdown. Replay
checks all digests, lengths, positions and continuity. A failed write
stops the gateway. The append-only incident log is independent of the
ring. Alert transitions store measured watts and the configured limit
after the existing state payload. A bad reading preserves the last
good measurement.

### Lighting and simulated announcements

A lighting zone has one weekly rule. TIMER_EDIT (30) stores its
configuration, TIMER_MISSED (31) records dispatch failures. Both times
are independent edges on the selected UTC days. Only the current
second is eligible. Invalid clocks and backward jumps inhibit runs.
Skipped edges during outages are never caught up. A successful manual
command holds until rule edit or explicit resume. The original actor's
current authorization and controller eligibility are checked each run.

REQUESTED and OUTCOME persist the controller request and acknowledged
result. Automatic requests carry their edge time in the same record
to prevent duplicate dispatch across reboot. The two former padding
bytes in the 44-byte snapshot store automatic and failure flags.
Failed or uncertain light and PA operations use the existing incident
lifecycle. The next healthy report clears the active condition while
the case still needs human disposition. Playback progression comes
from simulated endpoint state changes.

### Directory

On the first v2 start, Core appends one SHOP_EDIT per shop with a
fictional unit extension and published hours. Restart resumes at the
first missing listing. Listing changes supersede the old immutable
anchor's opening flag. The directory projection joins the current
account assignments at query time. Version conflicts require refresh.
The base catalog, account rows and earlier updates are preserved.

### Stock journal

A unit has 64 lifetime product slots. An ID is the unit's zero-based
index times 64 plus a one-based slot. Archive is permanent, requires
zero stock and reserves the SKU. Units 1 through 3 start with three
fictional articles each. Initial entries are ordinary system-created
PRODUCT_ADD records, seeded once by count on v2 start. Core serializes
the version check and commit without yielding to another request handler.
Every mutation is one complete product row in the existing append-only
journal. Failed writes publish nothing. The row includes creation and
modification times, creator, editor, price, threshold, quantity and
status. A nonzero quantity at or below threshold is low, zero is empty.
Changing thresholds re-evaluates the alert. Availability or archive
clears the alert. The most recent 64 opening and quantity movements per
unit are indexed newest first. Full history remains in the journal.
Replay reconstructs movements and transitions from consecutive records.

## M7 display record

The optional workstation MallFS file /data/display contains four bytes.
Byte 0 is ASCII M, byte 1 is version 1, byte 2 holds the flags and byte
3 is their one-byte complement. From bit zero up, the flags select the
compact sidebar, reduced motion, performance detail, 3D as the initial
map and orthographic projection. Reject other bits and invalid lengths.
The absence of a valid file selects defaults. Save is explicit in
Settings. These choices apply across users of one workstation. No
identity or session data is stored. Core database schema is unchanged.

## M7 synthetic still

The reserved Core path /data/frame.ppm stores one 24 × 16 RGB P6
image, 1,165 bytes including the header. Saving replaces the previous
image in one journalled write. No caller supplies a filename. Before
writing, Core appends a VIEWED record with operation 46, actor,
station, timestamp, camera and SHA-256 of the complete PPM at bytes
48–79. This records authorization even if storage subsequently fails.
Match the digest to the file when verifying an export. A grant alone
does not prove that the write completed. There is no recording history.
Protect the whole disk and backups as private. The record size, existing
records and tick-based energy retention are unchanged.
