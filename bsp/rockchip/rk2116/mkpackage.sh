#!/bin/bash

usage() {
    echo "Usage:"
    echo "    $0 [partition_setting] [rtt0|recovery]"
    echo ""
    echo "    Build all firmware"
    echo "        $0 board/evb1_v10/package-file            : output update.img"
    echo "            * RK_EVB1_RK2116G_V10"
    echo ""
    echo "        $0 board/evb1_v10_spinor/package-file     : output update.img"
    echo "            * RK_EVB1_RK2116G_V10(for nor flash)"
    echo ""
    echo "        $0 board/evb2_v10/setting.ini             : output Firmware.img"
    echo "            * RK_EVB2_RK2116M2"
    echo ""
    echo "    Build single firmware"
    echo "        $0 board/evb/package-file rtt0            : build rtt0"
    echo "        $0 board/evb/package-file recovery        : build recovery"
    echo ""
    echo ""
}

build_save(){

    echo "************* save image and env *************"

    BOARD_NAME=$1

    PARAMETER_FILE=$(echo $2 | awk -F/ '{print $1 "/" $2 "/" "parameter.txt"}')

    FIRMWARE_VER=$(cat $PARAMETER_FILE | grep "FIRMWARE_VER" | awk -F ':' '{gsub(/^[ \t]+/, "", $2); print $2}')

    if [ "$3" == "" ]; then
        DSP_DEMO_NAME="consumer_audio_pipe"
    else
        DSP_DEMO_NAME="$3_audio_pipe"
    fi

    DSP_DEMO_PATH="components/hifi4/rtt/dsp_fw/rk2116/$DSP_DEMO_NAME"

    SCRIPT_DIR=$(dirname $(realpath $BASH_SOURCE))
    BSP_DIR=$SCRIPT_DIR
    RK_ROOT_DIR=$(realpath $SCRIPT_DIR/../../../)
    cd $RK_ROOT_DIR

    MEM_LAYOUT_PATH=$(cat $BSP_DIR/.config | grep CONFIG_HIFI4_PROJECT_MEM_LAYOUT_FILE | awk -F'=' '{print $2}')
    MEM_LAYOUT_PATH="${MEM_LAYOUT_PATH//\"/}"
    CHIP_NAME=$(cat $BSP_DIR/.config | grep CONFIG_RKMCU_ | awk -F '_|=' '{print $3}')

    IMAGE_PATH=$SCRIPT_DIR/Image
    DATE=$(date  +%Y%m%d)
    DATE_HM=$(date  +%Y%m%d.%H%M)
    STUB_PATH=IMAGE/${DATE}/"${CHIP_NAME}"_"${BOARD_NAME}"_"$DATE_HM"_V"${FIRMWARE_VER}"_RELEASE_TEST
    STUB_PATH="$(echo $STUB_PATH | tr '[:lower:]' '[:upper:]')"

    export STUB_PATH=$RK_ROOT_DIR/$STUB_PATH
    export STUB_PATCH_PATH=$STUB_PATH/PATCHES

    echo "CHIP_NAME=$CHIP_NAME"
    echo "BOARD_NAME=$BOARD_NAME"
    echo "MEM_LAYOUT_PATH=$MEM_LAYOUT_PATH"
    echo "DSP_DEMO_PATH=$DSP_DEMO_PATH"

    mkdir -p $STUB_PATH

    #Generate patches
    .repo/repo/repo forall -c \
                "$SCRIPT_DIR/gen_patches_body.sh"
    #Copy stubs
    .repo/repo/repo manifest -r -o $STUB_PATH/manifest_${DATE_HM}.xml

    mkdir -p $STUB_PATCH_PATH/env
    cp  $BSP_DIR/.config $STUB_PATCH_PATH/env/
    cp  $BSP_DIR/rtconfig.h $STUB_PATCH_PATH/env/
    cp  $BSP_DIR/*.elf $STUB_PATCH_PATH/env/
    cp  $BSP_DIR/rtt.map $STUB_PATCH_PATH/env/

    cp  $RK_ROOT_DIR/$MEM_LAYOUT_PATH $STUB_PATCH_PATH/env/
    cp  -r $RK_ROOT_DIR/$DSP_DEMO_PATH $STUB_PATCH_PATH/env/

    mkdir -p $STUB_PATH/IMAGES/
    cp -rfL $IMAGE_PATH/* $STUB_PATH/IMAGES/

    echo "build save success"
}

# Check argument
if [ "$#" -lt 1 ]; then
    usage
    exit 1
fi

setting_file=$1

if [ ! -f "$setting_file" ]; then
    echo "Error: $setting_file not found."
    usage
    exit 1
fi

echo "config_file=$setting_file"

BOARD_NAME=$(echo "$setting_file" | awk -F'/' '{print $2}')
echo "BOARD_NAME=$BOARD_NAME"

build_save $BOARD_NAME $setting_file $2
