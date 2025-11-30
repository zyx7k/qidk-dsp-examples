#!/bin/bash

DSP_ARCH=${DSP_ARCH:-v73}
BUILD=${BUILD:-ReleaseG}
TOOLS_VERSION=${TOOLS_VERSION:-v88}

build_cmake hexagon DSP_ARCH=${DSP_ARCH} BUILD=${BUILD} $1
HEXAGON_BUILD_RESULT=$?
build_cmake android BUILD=${BUILD} DOMAIN_FLAG=3 HLOS_ARCH=64 VERBOSE=0 ANDROID_STL=c++_static $1
ANDROID_BUILD_RESULT=$?

if [ -f android_${BUILD}_aarch64/compile_commands.json ] && [ -f hexagon_${BUILD}_tool${TOOLS_VERSION}_${DSP_ARCH}/compile_commands.json ]; then
    jq -s '[.[][]]' android_${BUILD}_aarch64/compile_commands.json hexagon_${BUILD}_tool${TOOLS_VERSION}_${DSP_ARCH}/compile_commands.json > compile_commands.json
fi

if [ $HEXAGON_BUILD_RESULT -ne 0 ]; then
    echo "Hexagon build failed"
else
    echo "Hexagon build succeeded"
fi

if [ $ANDROID_BUILD_RESULT -ne 0 ]; then
    echo "Android build failed"
else
    echo "Android build succeeded"
fi

exit $((HEXAGON_BUILD_RESULT + ANDROID_BUILD_RESULT))
