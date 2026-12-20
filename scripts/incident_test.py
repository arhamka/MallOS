"""Check injected faults against the verified pre-launch MallDB prefix."""
import re
import struct


def fault_event(rows, log, device, bits, health=1):
    # An uncleared case survives reboot, even after the physical fault clears.
    prior = 0
    for off in range(0,len(rows),256):
        action,_,_,target = struct.unpack_from("<4I",rows,off+24)
        if target == device and action in (21,23):
            prior = 0 if action == 23 else off//256+1
    action = 20 if prior else 21
    pattern = (rf"device={device} event={action} health={health} bits={bits} "
               rf"incident=(\d+) stage=([12]) outcome=\d+ seq=(\d+)\r?\n")
    change = re.search(pattern,log)
    if not change:
        return None
    incident,stage,seq = map(int,change.groups())
    assert seq > len(rows)//256 and incident == (prior or seq)
    if not prior:
        assert stage == 1
    return f"event={seq} source={device} action={action}"
