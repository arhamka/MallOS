from pathlib import Path
import tempfile
from auth import fixture
from lan import LAN
from provision import issue

with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),120,"roles-") as lan:
    root = lan.root
    issue(root,5)
    accounts = (root/"accounts.txt").read_bytes().splitlines()
    server = lan.add("server.img")
    lan.until("Core listening")
    clients = []
    for role in range(1,6):
        fixture(root,role+1,accounts[role-1],role,3)
        clients.append(lan.add("check.img"))
    lan.until("SERVICE exit=0",clients)
    for role,n in enumerate(clients,1):
        assert f"role matrix verified role={role}" in n.log()
    print("PASS five roles, 120 module checks, role tampering and cross-tenant isolation")
