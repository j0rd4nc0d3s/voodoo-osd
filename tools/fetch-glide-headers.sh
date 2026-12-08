#!/bin/sh
# Download the Glide SDK headers into third_party/ from a pinned commit of a
# public mirror and verify each file by SHA-256. One directory per API and
# family: third_party/glide2x/{sst1,cvg,h3} and third_party/glide3x/{cvg,h3,h5}.
# The headers are NOT stored in this repository (see THIRD_PARTY_NOTICES.md).
# Usage: tools/fetch-glide-headers.sh [destination]
set -eu

REPO="sezero/glide"
COMMIT="2f226f0f9225ce8ee83e6a4a7042981e719d19ee"
DEST="${1:-third_party}"

# <directory under $DEST>  <path in mirror>  <sha256>
FILES=". LICENSE a65ccd270f7b418cbe3afce7ca385560d4dc87adeff3c55dcd717c425c320161
glide2x/sst1 swlibs/fxmisc/3dfx.h c87f79f136ee989390e4f8f3abeb51451402914a6f37432359aeffb1ff1c1439
glide2x/sst1 glide2x/sst1/glide/src/glide.h 1c8c8b88376dd4788f1fd96006633df79a3e58dc072402a850736c3f04c0c13e
glide2x/sst1 glide2x/sst1/glide/src/glidesys.h 0923eb12297386e0802c09ea31ea2141aef762744a492ace8a6bd71de4e1b142
glide2x/sst1 glide2x/sst1/glide/src/glideutl.h 5131919cbf730bcf58f82140ee4b3254940d65c80436e9ed04c00d137d31948d
glide2x/sst1 glide2x/sst1/init/sst1vid.h 1bb373f0cc988152a22ee2ce378ad52d5a43d97fd8d9e85fec94ec4a6096b102
glide2x/cvg swlibs/fxmisc/3dfx.h c87f79f136ee989390e4f8f3abeb51451402914a6f37432359aeffb1ff1c1439
glide2x/cvg glide2x/cvg/glide/src/glide.h 1c8c8b88376dd4788f1fd96006633df79a3e58dc072402a850736c3f04c0c13e
glide2x/cvg glide2x/cvg/glide/src/glidesys.h 3c4dc94d1582fd67157b9a4da936dbea0bd048f1b8b9cf347cc752f7afc8c978
glide2x/cvg glide2x/cvg/glide/src/glideutl.h 5131919cbf730bcf58f82140ee4b3254940d65c80436e9ed04c00d137d31948d
glide2x/cvg glide2x/cvg/incsrc/sst1vid.h 258bf06c4baae7727a7777b02f4c88dc8ff0ffb0346763ce6716496cf9c44f42
glide2x/h3 swlibs/fxmisc/3dfx.h c87f79f136ee989390e4f8f3abeb51451402914a6f37432359aeffb1ff1c1439
glide2x/h3 glide2x/h3/glide/src/glide.h 78288f94db8e7da3a66ff6bb4193e79f2c5309bd333407d599a2c52713aa098d
glide2x/h3 glide2x/h3/glide/src/glidesys.h 33b84a36018911b412054479069519fb9b91c4683c725e26774962230b22bdaa
glide2x/h3 glide2x/h3/glide/src/glideutl.h df61e047a7a6d17ae837512498c4f023a445e1ab261fda759deba89f89c33a99
glide2x/h3 glide2x/h3/incsrc/sst1vid.h f08f2a0df6daa082acde2e5679fed050ca72a1b259f96cae7511d2728a113d13
glide3x/cvg swlibs/fxmisc/3dfx.h c87f79f136ee989390e4f8f3abeb51451402914a6f37432359aeffb1ff1c1439
glide3x/cvg glide3x/cvg/glide3/src/glide.h 4c797def27548e388b33a3300f39ee01faba1e4442bf4611211f2ab5ca53c271
glide3x/cvg glide3x/cvg/glide3/src/glidesys.h c8f76aace231e372f795358be7ba24dc3fa04a152971ee2ede8ff80180cd89b4
glide3x/cvg glide3x/cvg/glide3/src/glideutl.h 42cdd3febc623772d07b73ac3a46dfed27e54ab007753fa65a2ff66c44935dc8
glide3x/cvg glide3x/cvg/incsrc/sst1vid.h abc22b3b8ed1c247730ece1d1c88fce94981304690ff97ca27fc192b44853862
glide3x/h3 swlibs/fxmisc/3dfx.h c87f79f136ee989390e4f8f3abeb51451402914a6f37432359aeffb1ff1c1439
glide3x/h3 glide3x/h3/glide3/src/glide.h a2f5a0b61e2d24ec86f3b8792260c00de9ed278495df6b0413e57e8c64807d1f
glide3x/h3 glide3x/h3/glide3/src/glidesys.h e36863d6a71fa1abdafba2b74f3d33b3575681e720b75d2b925493fc78619ddb
glide3x/h3 glide3x/h3/glide3/src/glideutl.h 04fa03586f235eb70aebe7d57bb47008fe761af4c27b3a080b1906870bbe6650
glide3x/h3 glide3x/h3/glide3/src/g3ext.h 2432652ab8a7a44b2cf853c0521c91add9d7b49b308c6e3639b51c8aa7e1a9ad
glide3x/h3 glide3x/h3/incsrc/sst1vid.h 7549979a32779d01960ba209b89bea2486b6569d9d746b41d3ae226bb178fe37
glide3x/h5 swlibs/fxmisc/3dfx.h c87f79f136ee989390e4f8f3abeb51451402914a6f37432359aeffb1ff1c1439
glide3x/h5 glide3x/h5/glide3/src/glide.h 02bb4ad6ea4fbdc626c72c130330184fac724765975fd7b02da979d88082b19d
glide3x/h5 glide3x/h5/glide3/src/glidesys.h f7f9979e4a63553f5c40e44f9bc94ba9771d5ad91ef5d2f3f8bd531a4d611a2d
glide3x/h5 glide3x/h5/glide3/src/glideutl.h 43b3d428082c023f176fbd1427d6de5f60b341e25213d3609ef558ed69eaafe3
glide3x/h5 glide3x/h5/glide3/src/g3ext.h 5ebb701e16c8c747f0bde0cc777cda58b520b111f5985f345e89e855856dae54
glide3x/h5 glide3x/h5/incsrc/sst1vid.h e53a5083ac8729d78756d70af2cdc5b7d620959e68d595542ef89b9381c6a335"

echo "$FILES" | while read -r dir path sum; do
    out="$DEST/$dir/$(basename "$path")"
    mkdir -p "$DEST/$dir"
    curl --fail --silent --show-error --location --proto '=https' --tlsv1.2 \
        --output "$out" \
        "https://raw.githubusercontent.com/$REPO/$COMMIT/$path"
    echo "$sum  $out" | sha256sum -c --quiet -
done
echo "Glide headers OK in $DEST (commit $COMMIT)"
