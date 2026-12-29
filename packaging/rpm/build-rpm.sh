#!/usr/bin/env bash
# Build an RPM from the current git commit using rpmbuild.
# Run on Fedora / RHEL / openSUSE with rpm-build installed.
set -euo pipefail
root="$(cd "$(dirname "$(readlink -f "$0")")/../.." && pwd)"
version="$(sed -n "s/^[[:space:]]*version[[:space:]]*:[[:space:]]*'\([^']*\)'.*/\1/p" "$root/meson.build" | head -1)"
outdir="${1:-$root/dist}"
topdir="$outdir/rpmbuild"
mkdir -p "$topdir"/{SOURCES,SPECS,BUILD,RPMS,SRPMS}
tar --exclude-vcs \
    --exclude='./build' \
    --exclude='./dist' \
    --exclude='./result' \
    --exclude='./.ruff_cache' \
    --exclude='*/__pycache__' \
    --transform "s,^\.,live-chat-overlay-$version," \
    -czf "$topdir/SOURCES/live-chat-overlay-$version.tar.gz" -C "$root" .
rpmbuild -ba --define "_topdir $topdir" \
    "$root/packaging/rpm/live-chat-overlay.spec"
echo "RPMs are in $topdir/RPMS"
