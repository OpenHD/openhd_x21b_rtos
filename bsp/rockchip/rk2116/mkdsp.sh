#!/bin/bash

base_dir=$(cd ../../../ && pwd)
buildtool_dir=${base_dir}/components/hifi4
TARGET_BUILD=HIFI_64_64_64_256
chip_type=rk2116
chip_sub_type=g
target=all
dsp_core_num=2

usage() {
    echo "Usage:"
    echo ""
    echo "    Prerequisites:"
    echo "        export XTENSA_INSTALL_PATH=/path/to/xtensa/install"
    echo ""
    echo "    Build all firmware"
    echo "        $0 consumer_audio_pipe dsp0[-clean|-rebuild] ATMOS_ENABLE=1 DTS_ENABLE=1    : output consumer_audio_pipe_dsp0.bin"
    echo "        $0 consumer_audio_pipe dsp1[-clean|-rebuild]                                : output consumer_audio_pipe_dsp1.bin"
    echo ""
    echo "        $0 vehicle_audio_pipe dsp0[-clean|-rebuild] ATMOS_ENABLE=1 DTS_ENABLE=1   : output vechicle_audio_pipe_dsp0.bin"
    echo "        $0 vehicle_audio_pipe dsp1[-clean|-rebuild] ATMOS_ENABLE=1 DTS_ENABLE=1   : output vechicle_audio_pipe_dsp1.bin"
    echo ""
    echo "        Example: $0 consumer_audio_pipe dsp0 ATMOS_ENABLE=1 DTS_ENABLE=1 V=1"
    echo ""
    echo ""
    exit 1
}


# Check if XTENSA_INSTALL_PATH is set
if [ -z "$XTENSA_INSTALL_PATH" ]; then
    echo "Error: XTENSA_INSTALL_PATH environment variable is not set"
    echo "Please set XTENSA_INSTALL_PATH to your Xtensa installation path"
    echo "Example: export XTENSA_INSTALL_PATH=/path/to/xtensa/install"
    exit 1
fi

# Validate XTENSA_INSTALL_PATH exists
if [ ! -d "$XTENSA_INSTALL_PATH" ]; then
    echo "Error: XTENSA_INSTALL_PATH directory does not exist: $XTENSA_INSTALL_PATH"
    exit 1
fi

parse_args () {
    project_name=$1
    if [[ "$project_name" != "consumer_audio_pipe" && "$project_name" != "vehicle_audio_pipe" ]]; then
        usage
    fi

    # Parse DSP target with action using string splitting
    dsp_target=$2

    # Extract DSP number directly from string (dsp0 -> 0, dsp1 -> 1)
    if [[ "$dsp_target" =~ ^dsp([0-9]+) ]]; then
        dsp_num=${BASH_REMATCH[1]}
        if [ $dsp_num -ge $dsp_core_num ]; then
            echo "Error: DSP number out of range, dsp_core_num: ${dsp_core_num}"
            usage
            exit 1
        fi
    else
        usage
    fi

    # Extract action - only if there's a dash in the string
    if [[ "$dsp_target" == *"-"* ]]; then
        action=${dsp_target#*-}    # Extract action after dash
    else
        action=""                  # No action if no dash
    fi

    # Set target based on action
    if [[ -z "$action" ]]; then
        target=all
    elif [[ "$action" == "clean" ]]; then
        target=clean
    elif [[ "$action" == "rebuild" ]]; then
        target=rebuild
    else
        usage
    fi

    # make parameters
    MAKE_PARAMS="${@:3}"

    export AUDIO_PIPE_NAME=$1
    export PROJECT_NAME=${project_name}_dsp${dsp_num}
    export DSP_NAME=dsp${dsp_num}
    export DSP_NUMBER=${dsp_num}

    export xt_build_project=${PROJECT_NAME}
    export xt_project=${PROJECT_NAME}
    export xt_tools=${XTENSA_INSTALL_PATH}/tools/RI-2022.10-linux/XtensaTools
    export xt_project_loc=${base_dir}/components/hifi4/samples/${chip_type}/${AUDIO_PIPE_NAME}/${PROJECT_NAME}
    export xt_exe=bin/${TARGET_BUILD}/Release/${PROJECT_NAME}

    cd ${base_dir}/components/hifi4/samples/${chip_type}/${AUDIO_PIPE_NAME}
    echo "Project: ${xt_project}"
}

build_dsp () {
    core_num=$(cat /proc/cpuinfo | grep "processor" | wc -l)
    echo "Make parameters: ${MAKE_PARAMS}"
    make -f Makefile -j${core_num} all ${MAKE_PARAMS}
}

clean_dsp () {
    core_num=$(cat /proc/cpuinfo | grep "processor" | wc -l)
    make -f Makefile -j${core_num} clean
}

rebuild_dsp () {
    core_num=$(cat /proc/cpuinfo | grep "processor" | wc -l)
    echo "Cleaning first..."
    make -f Makefile -j${core_num} clean
    if [ $? -ne 0 ]; then
        echo "Error: clean failed"
        return 1
    fi
    echo "Building..."
    make -f Makefile -j${core_num} all ${MAKE_PARAMS}
}

pre_build () {
    python3 ${buildtool_dir}/tools/mkld.py --chip-type ${chip_type} --chip-sub-type ${chip_sub_type}
}

post_build () {
    python3 ${buildtool_dir}/tools/xplorer_mkfw.py --add_res_header
}

main () {
    parse_args $@
    if [ ${target} == "all" ]; then
        pre_build
        if [ $? -ne 0 ]; then
            echo "Error: pre_build failed"
            exit 1
        fi
        build_dsp
        if [ $? -ne 0 ]; then
            echo "Error: build_dsp failed"
            exit 1
        fi
        post_build
        if [ $? -ne 0 ]; then
            echo "Error: post_build failed"
            exit 1
        fi
    elif [ ${target} == "clean" ]; then
        clean_dsp
        if [ $? -ne 0 ]; then
            echo "Error: clean_dsp failed"
            exit 1
        fi
    elif [ ${target} == "rebuild" ]; then
        pre_build
        if [ $? -ne 0 ]; then
            echo "Error: pre_build failed"
            exit 1
        fi
        rebuild_dsp
        if [ $? -ne 0 ]; then
            echo "Error: rebuild_dsp failed"
            exit 1
        fi
        post_build
        if [ $? -ne 0 ]; then
            echo "Error: post_build failed"
            exit 1
        fi
    fi
}

main $@
