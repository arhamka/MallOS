# Next steps after M3

Keep feature/userland-gui separate from main pending explicit review
and merge authorization. Preserve the M1 tag and M2 history.
[Reproduce the checks](TEST_REPORT.md) when changing toolchains.

M4 needs explicit authorization. The first task is isolated VirtIO
network discovery and bidirectional traffic between two QEMU nodes.
Follow with the specified network stack, authenticated encrypted
channel, server-side identity and role checks, and delivery of the first
server event. Replace the M3 unavailable response only after end-to-end
authentication is verified. No production credentials belong in images.

Keep the project-wide one-hour reliability soak, scheduler comparisons
and broader security tests on the final acceptance list. Keep mall
equipment simulated. All life-safety exclusions remain in force.
