#!/usr/bin/env bash
# Run from the source root with the private X11 tools available.
set -euo pipefail
case "${ACCEL:-}" in kvm|tcg) ;; *) echo "Set ACCEL to kvm or tcg" >&2; exit 2 ;; esac
python3 -c 'import sys; sys.exit("Python assertions required" if not __debug__ else 0)'
export PYTHONUNBUFFERED=1
directory=build/m7-final-$ACCEL
mkdir -p "$directory"
verify_stage() {
    local label=$1
    shift
    local file="$directory/$label.log"
    printf '%s  %s  %s\n' "$(date -u +%FT%TZ)" "$ACCEL" "$label"
    if ! "$@" >"$file" 2>&1; then
        tail -n 25 "$file"
        echo "Failed $label. See $file" >&2
        exit 1
    fi
    tail -n 2 "$file"
    printf '%s  %s passed\n' "$(date -u +%FT%TZ)" "$label" >>"$directory/progress.txt"
}
: >"$directory/progress.txt"
verify_stage oracle python3 scripts/reliability_test.py
verify_stage build make -sj8 images
sha256sum build/{mallos.elf,initrd.tar,server.img,workstation.img} >"$directory/before.sha256"
verify_stage regression make -s regression
verify_stage stress make -s stress
verify_stage images make -sj8 images
verify_stage restored sha256sum -c "$directory/before.sha256"
verify_stage account-test make -s account-test
if [[ -d private && -d private-five ]]; then
    verify_stage issued-accounts python3 scripts/accounttest.py --profiles private private-five
fi
verify_stage pointer-test make -s pointer-test
verify_stage gtk python3 scripts/launchtest.py --gtk
verify_stage m5-integration make -s m5-integration
verify_stage m6-integration make -s m6-integration
verify_stage raster make -s raster-test
verify_stage scheduler make -s scheduler-lab
for suite in shell_test twin_test orbit_test hd_test resource_test display_latency; do
    verify_stage "$suite" python3 "scripts/$suite.py"
done
verify_stage reproducible make -s reproducible
verify_stage unchanged sha256sum -c "$directory/before.sha256"
verify_stage theme_test python3 scripts/theme_test.py
echo "PASS full regression on $ACCEL"
