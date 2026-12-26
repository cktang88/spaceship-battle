#!/bin/bash
# Optional development headers for one-pass editorial delivery on Debian trixie.
# The runtime packages are shared with the installed ffmpeg executable.
set -euo pipefail
if test -f /usr/include/x86_64-linux-gnu/libavformat/avformat.h && \
   test -f /usr/include/x86_64-linux-gnu/libavcodec/avcodec.h && \
   test -f /usr/include/x86_64-linux-gnu/libavutil/opt.h; then
    echo "Using installed headers"
    exit 0
fi
mkdir -p workshop/codecs
cd workshop/codecs
while read -r digest package; do
    file="${package}-dev_7.1.5-0+deb13u1_amd64.deb"
    if ! test -s "$file"; then
        curl -fsSL --retry 2 -o "$file.part" "https://deb.debian.org/debian/pool/main/f/ffmpeg/$file"
        printf '%s  %s\n' "$digest" "$file.part" | sha256sum -c -
        mv "$file.part" "$file"
    fi
    printf '%s  %s\n' "$digest" "$file" | sha256sum -c -
    dpkg-deb -x "$file" .
done <<'PACKAGES'
36f190f54441bd3bac0eddcfa4713e41c3b41da6476ac9bb868cc3c9f027fe02 libavcodec
73edfc824646be309a8379b2e7dd2faa3b9806815ae815651b8ec15f1088da0e libavformat
71aae526cbdb5fb55cb8269427769eca120308393f70590843ba4d1a1b6befdd libavutil
PACKAGES
