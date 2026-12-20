# MallDB v1

The server owns /data/core on a MallFS v2 volume. VFS denies other
processes even read access, reserves creation for CAP_SERVER, denies
unlink and accepts writes only at EOF. A single writer publishes in
memory only after one successful SAVE. Each operation appends one
256-byte record, including both its mutation and audit envelope. A
record never crosses a filesystem block. The filesystem journal covers
the entire operation. Database open scans 16 records per read and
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
