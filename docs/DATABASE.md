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
