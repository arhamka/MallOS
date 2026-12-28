#!/usr/bin/env bash
set -euo pipefail
compiler=/mnt/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe
[[ -x "$compiler" ]] || { echo "Windows .NET Framework 4.x C# compiler unavailable" >&2; exit 1; }
mkdir -p build/windows
"$compiler" /nologo /target:winexe /platform:x64 /optimize+ /warnaserror+ /reference:System.Windows.Forms.dll /reference:System.Drawing.dll /reference:System.Web.Extensions.dll "/out:$(wslpath -w "$PWD/build/windows/MallOS.exe")" "$(wslpath -w "$PWD/windows/MallOS.cs")"
cp --update=none windows/MallOS.ini build/windows/
chmod u+x build/windows/MallOS.exe
file build/windows/MallOS.exe
