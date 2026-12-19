# Next steps after M2

Keep `feature/kernel-core` separate from `main` pending review and
authorization. Preserve the M1 tag. Reproduce the [integration checks](TEST_REPORT.md)
before merging.

M3 requires separate authorization. Its first task is PS/2 controller
initialization and bounded keyboard IRQ delivery using the MADT routing
and scheduler established in M2. Verify key events on both images before
adding mouse support, disk access, initrd loading and the first MallShell
login screen. Keep mall device operations simulated and preserve the
project's life-safety exclusions.
