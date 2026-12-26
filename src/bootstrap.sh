#!/bin/bash
# Obtain local headers matching Debian trixie's Embree runtime without root.
set -euo pipefail
mkdir -p workshop/tools
cd workshop/tools
if [[ -f /usr/include/embree4/rtcore.h && -f /usr/include/glm/glm.hpp && -f /usr/include/nlohmann/json.hpp ]]; then
    echo "Found system development headers"
    exit 0
fi

while read -r digest package; do
    file=${package##*/}
    if ! test -s "$file"; then
        curl -fsSL --retry 2 -o "$file.part" "https://deb.debian.org/debian/pool/main/$package"
        printf '%s  %s\n' "$digest" "$file.part" | sha256sum -c -
        mv "$file.part" "$file"
    fi
    printf '%s  %s\n' "$digest" "$file" | sha256sum -c -
    dpkg-deb -x "$file" .
done <<'PACKAGES'
674a8b3d1a00612f46730da29f4cc146267b4917bbf0242113d0568429e78726 e/embree/libembree-dev_4.3.3+dfsg-1_amd64.deb
1e9a057d3b9e8224f10c0a32296f3e13006cdd3cbc296b811fa6bd074bbab85e g/glm/libglm-dev_0.9.9.8+ds-9_all.deb
741a6a32f61a14eaf9560ba1814b27da8e78fa3b9bed9e8867ab46316ddf3793 n/nlohmann-json3/nlohmann-json3-dev_3.11.3-2.1_all.deb
PACKAGES
