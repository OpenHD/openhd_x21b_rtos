#!/bin/bash

usage() {
    echo "Usage:"
    echo "    $0 [partition_setting] [rtt0|rtt1|recovery|soundbar|partybox|gamebar|audio_pipe|rkstudio_test]"
    echo
    echo "    Save firmware"
    echo "        $0 board/adsp_demo/setting.ini            : output Firmware.img, default framework"
    echo "        $0 board/adsp_demo/setting.ini audio_pipe : output Firmware.img, audio_pipe framework"
    echo "            * RK_AUTOMOTIVE_DSP_DEMO_RK2118M_V10_2024-01-25 or RK_EVB2_AUTOMOTIVE_DSP_RK2118M_V20_20240415"
    echo
    echo "        $0 board/evb/package-file                 : output update.img"
    echo "            * RK_EVB1_RK2118G_V10_20240219 (spi nor flash)"
    echo
    echo "        $0 board/evb_nand/package-file            : output update.img"
    echo "            * RK_EVB1_RK2118G_V10_20240219 (spi nand flash)"
    echo
    echo "        $0 board/evb1_v20/package-file            : output update.img"
    echo "            * RK_EVB1_RK2118G_V20_20240424 or RK_EVB1_RK2118G_V21_20241010 (spi nand flash)"
    echo
    echo "        $0 board/evb3_v10/package-file            : output update.img"
    echo "            * RK_EVB3_RK2118G_V10_20240715 (spi nand flash)"
    echo
    echo "    Save single firmware"
    echo "        $0 board/evb/package-file rtt0            : build rtt0 for cpu0 with board evb"
    echo "        $0 board/evb/package-file rtt1            : build rtt1 for cpu1 with board evb"
    echo "        $0 board/evb/package-file recovery        : build recovery for cpu0 with board evb"
    echo
    echo "    Save soundbar demo"
    echo "        $0 board/evb/package-file soundbar        : build soundbar demo"
    echo "            * components/hifi4/rtt/dsp_fw/evb_soundbar_demo/"
    echo "            * components/hifi4/rtt/rkstudio_bin/evb_soundbar_demo.bin"
    echo
}

build_save(){

    echo "************* save image and env *************"

    BOARD_NAME=$1

    PARAMETER_FILE=$(echo $2 | awk -F/ '{print $1 "/" $2 "/" "parameter.txt"}')

    FIRMWARE_VER=$(cat $PARAMETER_FILE | grep "FIRMWARE_VER" | awk -F ':' '{gsub(/^[ \t]+/, "", $2); print $2}')

    if [ "$3" == "" ]; then
        DSP_DEMO_NAME="evb_soundbar_demo"
    else
        DSP_DEMO_NAME="evb_$3_demo"
    fi

    DSP_DEMO_PATH="components/hifi4/rtt/dsp_fw/$DSP_DEMO_NAME"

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
    cp  $BSP_DIR/rtthread.map $STUB_PATCH_PATH/env/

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
