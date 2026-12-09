#!/bin/sh
set -eu

if [ "$#" -ne 1 ] || [ -e "$1" ]; then
    echo "Usage: $0 <new-package-directory>" >&2
    exit 1
fi

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
mkdir -p "$1/inst/include"
cp -R "$root/r-package/." "$1/"
cp -R "$root/include/tada" "$1/inst/include/"
cp "$root/LICENSE" "$1/LICENSE.md"
