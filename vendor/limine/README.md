# Limine v8.7.0

The x86-64 UEFI loader, C header and licence are unmodified files from
[the v8.7.0-binary tag](https://github.com/limine-bootloader/limine/tree/aad3edd370955449717a334f0289dee10e2c5f01).
The executable is distributed under the [BSD 2-Clause licence](LICENSE).
The header includes its own BSD Zero Clause notice.

Normal builds verify the local files against `SHA256SUMS` and work offline.
To reproduce the download in an empty directory, run the following commands
and compare with the checked-in manifest before replacing any files.

```sh
commit=aad3edd370955449717a334f0289dee10e2c5f01
curl -fsSL --max-time 60 "https://raw.githubusercontent.com/limine-bootloader/limine/$commit/{BOOTX64.EFI,limine.h,LICENSE}" -o '#1'
sha256sum BOOTX64.EFI limine.h LICENSE
```
