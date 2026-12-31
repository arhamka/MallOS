# MallOS v1.0.0 — Graphite

**Initial public release · Project lead and repository owner Muhammad Arham Kashif ([@arhamka](https://github.com/arhamka))**

[Repository](https://github.com/arhamka/MallOS) · [Release, assets and SHA-256](https://github.com/arhamka/MallOS/releases/tag/v1.0.0) · [Tagged source](https://github.com/arhamka/MallOS/tree/v1.0.0) · [Boot workflow](https://github.com/arhamka/MallOS/actions/workflows/boot.yml) · [Quick start](QUICK_START.md) · [Manual](USER_MANUAL.md)

## Distribution

The release kit is **MallOS-v1.0.0-Graphite.zip**. It includes the
Windows controller and portable INI, two boot disks, MallOS-source.tar.gz,
the editable manual and its PDF, Quick Start, demonstration guide,
silent post-login tour, native captures, release notes, MIT license and
third-party notices. The [installation and verification procedure](RELEASE.md)
distinguishes the external SHA256SUMS download from the manifest inside
the ZIP. REVISION records the full commit. The release page carries
the post-build receipt, including the ZIP digest and CI links. These
values can only be generated after this document has been committed.

## Stage 4 preparation

The starting revision was 5d4234e. The kernel, workstation, server,
controller and simulator sources match the tested candidate. The
public configuration points to a new Linux project, separate from
any prior installation. The retained binaries display M7.2 build labels.

| File | Verified SHA-256 |
|---|---|
| server.img | `d3b2792a007f685987b6b2b03d673122cccc6cdd6a5bc9b0bb9245adf2e1fb1e` |
| workstation.img | `cac61b0532b8f869f6374c699da7c1459747f6f465ffe792a8c0c6b532bfe0e2` |
| MallOS.exe | `98979607273d19ec4925f910716bc4cf3f0e21aee98a55e2f8f34f02537078eb` |
| MallOS.mp4 | `68e36c706105d6c638cc615d6d66cf7535af19bf04a0aab4680b12c6ec2a3be5` |

- Rebuilt the starting source independently. Two further clean builds agreed on the ELF, initrd and both images. TCG passed server, workstation, invalid role and probe checks, including framebuffer and input.
- Word rendered 64 manual pages and two Quick Start pages. All 1,253 text paragraphs matched, including table cells. The 29 embedded captures matched the reviewed sources. Checked A4 geometry, page numbering and all 18 chapter links.
- Reviewed reachable objects and refs, metadata, issued-data matches, nested archives, the two previous CI logs, Office parts, boot media, native captures and all 505 decoded video frames in contact sheets. Gitleaks reported no leaks in the starting history or CI logs. Inventory fixture strings in a shared protocol field are product descriptions. Upstream copyright contacts remain in their published notices.
- Matched all seven prerelease downloads to authenticated digests and local copies. Removed the academic downloads, old kit and obsolete checksum lists after private backup. The retained technical history was approved separately. See [license scope and credits](PUBLICATION.md).

## Prior evidence and limits

[Stage 1](FINAL_STAGE_1_REPORT.md) recorded 299 passes including Windows Explorer
and cold WSL. The [23-stage suites](TEST_REPORT.md), [one-hour exercises](RELIABILITY.md),
five simultaneous roles and [scheduler measurements](SCHEDULER.md) are
historical. The release uses the same guest image bytes. No new hour is
claimed. A clean Windows installation, physical hardware and every
editor or desktop configuration have not been tested.

Use an isolated educational network with synthetic CCTV and silent PA.
The unsigned launcher requires a trusted WSLg environment. Host load
affects timing and storage pressure can interrupt startup. See
[operating limits](KNOWN_ISSUES.md). No production, physical device or
life-safety deployment is certified.
