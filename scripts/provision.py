"""Create a private development CA and per-VM EC credentials offline."""
import datetime as dt
import hashlib
import os
from pathlib import Path
import struct

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.x509.oid import NameOID, ExtendedKeyUsageOID

DER = serialization.Encoding.DER
RAW = serialization.Encoding.X962
POINT = serialization.PublicFormat.UncompressedPoint
LIMIT = 32


def identity(label, issuer=None, server=False, expired=False):
    key = ec.generate_private_key(ec.SECP256R1())
    ca = issuer is None
    subject = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, label)])
    now = dt.datetime.now(dt.timezone.utc)
    cert = (x509.CertificateBuilder().subject_name(subject)
            .issuer_name(subject if ca else issuer[1].subject)
            .public_key(key.public_key()).serial_number(x509.random_serial_number())
            .not_valid_before(now - dt.timedelta(days=3))
            .not_valid_after(now + dt.timedelta(days=-1 if expired else 90))
            .add_extension(x509.BasicConstraints(ca=ca, path_length=0 if ca else None), True)
            .add_extension(x509.KeyUsage(not ca, False, False, False, False,
                                         ca, ca, False, False), True))
    if not ca:
        usage = ExtendedKeyUsageOID.SERVER_AUTH if server else ExtendedKeyUsageOID.CLIENT_AUTH
        cert = (cert.add_extension(x509.SubjectAlternativeName([x509.DNSName(label)]), False)
                .add_extension(x509.ExtendedKeyUsage([usage]), False))
    return key, cert.sign(key if ca else issuer[0], hashes.SHA256())


def write_secret(path, data):
    with path.open("xb") as out:
        os.fchmod(out.fileno(), 0o600)
        out.write(data)


def accounts(root, idle=300, lifetime=1800):
    """Store only Argon2id hashes and salts in the server bootstrap file."""
    import ctypes
    import secrets
    import string
    lib = ctypes.CDLL("libargon2.so.1")
    fn = lib.argon2id_hash_raw
    fn.argtypes = [ctypes.c_uint32]*3 + [ctypes.c_void_p, ctypes.c_size_t]*3
    fn.restype = ctypes.c_int
    names = ("admin", "manager", "security", "facilities", "tenant", "disabled")
    rows = struct.pack("<4I", 0x31434341, idle, lifetime, len(names))
    credentials = []
    for i, name in enumerate(names):
        password = "".join(secrets.choice(string.ascii_lowercase) for _ in range(14))
        salt = secrets.token_bytes(16)
        digest = ctypes.create_string_buffer(32)
        if fn(2, 19456, 1, password.encode(), len(password), salt, 16, digest, 32):
            raise RuntimeError("Argon2id provisioning failed")
        role = i+1 if i < 5 else 3
        rows += struct.pack("<32s16s32s4I2Q", name.encode(), salt, digest.raw, role,
                            1 if role == 5 else 0, int(i != 5), 0, 0, 0)
        credentials.append(name + " " + password)
    write_secret(root/"accounts.bin", rows)
    write_secret(root/"accounts.txt", ("\n".join(credentials)+"\n").encode())


def issue(root, count=3, scenario=None, idle=300, lifetime=1800):
    if not 1 <= count < LIMIT:
        raise ValueError("Choose 1 to 31 workstations")
    accounts(root, idle, lifetime)
    ca = identity("MallOS Development Root")
    name = "wrong.internal" if scenario == "name" else "core.internal"
    server = identity(name, ca, server=True)
    nodes = {1: server}
    for i in range(2, count+2):
        issuer = identity("Other Root") if scenario == "trust" and i == 2 else ca
        nodes[i] = identity(f"ws-{i:02}.internal", issuer, expired=scenario == "expired" and i == 2)
    pins = {i: hashlib.sha256(v[1].public_bytes(DER)).digest() for i, v in nodes.items()}
    if scenario == "unknown":
        del pins[2]
    if scenario == "pin":
        pins[1] = bytes(32)
    for i, (key, cert) in nodes.items():
        dn = ca[1].subject.public_bytes()
        point = ca[0].public_key().public_bytes(RAW, POINT)
        private = key.private_numbers().private_value.to_bytes(32, "big")
        leaf = cert.public_bytes(DER)
        if len(dn) > 128 or len(leaf) > 1024:
            raise ValueError("Credential size")
        allowed = pins if i == 1 else {1: pins[1]}
        data = struct.pack("<4sIII128s65s32s1024s", b"MC01", i, len(dn), len(leaf),
                           dn, point, private, leaf)
        data += b"".join(allowed.get(k, bytes(32)) for k in range(1, LIMIT+1))
        write_secret(root / f"{i}.node", data)
    write_secret(root/"ca.der", ca[1].public_bytes(DER))
    write_secret(root/"ca.pem", ca[0].private_bytes(serialization.Encoding.PEM,
                 serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--workstations", type=int, default=3)
    args = parser.parse_args()
    args.directory.mkdir(mode=0o700, parents=True)
    issue(args.directory, args.workstations)
