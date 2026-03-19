#! /bin/bash

export LC_ALL=C.UTF-8
export LANG=C.UTF-8



CUR_DIR=$(pwd)
TOOLS=$CUR_DIR/../tools
IMAGE=$(pwd)/Image

# Get lzma version information
VERSION_OUTPUT=$(lzma --version 2>/dev/null)

# Check if lzma exists
if [ $? -ne 0 ]; then
    echo "Error: lzma command not found"
    exit 1
fi

# Extract version number and check if it's 9.22
if echo "$VERSION_OUTPUT" | grep -q "9.22"; then
    echo "lzma version check passed: 9.22"
else
    echo "Error: lzma version is not 9.22"
    echo "Current lzma version information:"
    echo "$VERSION_OUTPUT"
    exit 1
fi

rm "$IMAGE"/*.lzma

for img_file in "$IMAGE"/*.img; do
    if [ -f "$img_file" ]; then
        lzma -z -k -5 "$img_file"
    fi
done



parameter_file=$(echo $1 | awk -F/ '{print $1 "/" $2 "/" "parameter.txt"}')

cp "$1" "$1.bk"


path=$1
$TOOLS/sign_tool/bin/afptool -pack ${path%package-file*} $IMAGE/update_ota_bak.img $path
cp "$1.bk" "$1"
rm "$1.bk"

$TOOLS/sign_tool/bin/rkImageMaker "-RK2116" $IMAGE/MiniLoaderAllPSRAM.bin $IMAGE/update_ota_bak.img tmp_update_ota_bak.img -os_type:rt-thread
mv tmp_update_ota_bak.img $IMAGE/update_ota.img.lzma

rm $IMAGE/update_ota_bak.img
find "$IMAGE" -type f -name "*.lzma" -not -name "update_ota.img.lzma" -print0 | while IFS= read -r -d '' file; do
    #echo "del: $file"
    rm -f "$file"
done


