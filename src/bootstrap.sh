#!/bin/bash
# Obtain local headers matching Debian trixie's Embree runtime without root.
set -e
mkdir -p workshop/tools
cd workshop/tools
for package in e/embree/libembree-dev_4.3.3+dfsg-1_amd64.deb g/glm/libglm-dev_0.9.9.8+ds-9_all.deb n/nlohmann-json3/nlohmann-json3-dev_3.11.3-2.1_all.deb; do
    file=${package##*/}
    if ! test -s "$file"; then curl -fsSL --retry 2 -o "$file" "https://deb.debian.org/debian/pool/main/$package"; fi
    dpkg-deb -x "$file" .
done
