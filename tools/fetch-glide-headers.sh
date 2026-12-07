#!/bin/sh
# Download the Glide 2.x SDK headers into third_party/glide2x/ from a pinned
# commit of a public mirror and verify each file by SHA-256.
# The headers are NOT stored in this repository (see THIRD_PARTY_NOTICES.md).
set -eu

REPO="sezero/glide"
COMMIT="2f226f0f9225ce8ee83e6a4a7042981e719d19ee"
DEST="${1:-third_party/glide2x}"

# <path in mirror>  <sha256>
FILES="swlibs/fxmisc/3dfx.h c87f79f136ee989390e4f8f3abeb51451402914a6f37432359aeffb1ff1c1439
glide2x/sst1/glide/src/glide.h 1c8c8b88376dd4788f1fd96006633df79a3e58dc072402a850736c3f04c0c13e
glide2x/sst1/glide/src/glidesys.h 0923eb12297386e0802c09ea31ea2141aef762744a492ace8a6bd71de4e1b142
glide2x/sst1/glide/src/glideutl.h 5131919cbf730bcf58f82140ee4b3254940d65c80436e9ed04c00d137d31948d
glide2x/sst1/init/sst1vid.h 1bb373f0cc988152a22ee2ce378ad52d5a43d97fd8d9e85fec94ec4a6096b102
LICENSE a65ccd270f7b418cbe3afce7ca385560d4dc87adeff3c55dcd717c425c320161"

mkdir -p "$DEST"
echo "$FILES" | while read -r path sum; do
    name=$(basename "$path")
    curl --fail --silent --show-error --location --proto '=https' --tlsv1.2 \
        --output "$DEST/$name" \
        "https://raw.githubusercontent.com/$REPO/$COMMIT/$path"
    echo "$sum  $DEST/$name" | sha256sum -c --quiet -
done
echo "Glide 2.x headers OK in $DEST (commit $COMMIT)"
