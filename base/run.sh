#!/bin/bash

BIN_NAME=$(basename $(pwd))
BUILD=${BUILD:-ReleaseG}
TOOLS_VERSION=${TOOLS_VERSION:-v88}
DSP_ARCH=${DSP_ARCH:-v73}
DSP_LIBRARY_PATH=/vendor/lib/rfsa/dsp/sdk
HEXAGON_TOOLS_ROOT=${DEFAULT_HEXAGON_TOOLS_ROOT}
DSP_DIR=hexagon_${BUILD}_tool${TOOLS_VERSION}_${DSP_ARCH}
HLOS_DIR=android_${BUILD}_aarch64
DATASET=$2
EXPERIMENT=$3

set -x

case $1 in
upload)
	adb wait-for-device root
    adb remount
	adb logcat -c
	adb shell mkdir -p ${DSP_LIBRARY_PATH}
	adb shell mkdir -p /vendor/bin
	adb push ${HLOS_DIR}/ship/${BIN_NAME} /vendor/bin/
	adb push ${HLOS_DIR}/ship/lib${BIN_NAME}.so /vendor/lib64/
	adb push ${HLOS_DIR}/libitrace.so /vendor/lib64/
	adb shell chmod 777 /vendor/bin/${BIN_NAME}
	adb push ${DSP_DIR}/ship/libc++.so* ${DSP_LIBRARY_PATH}
	adb push ${DSP_DIR}/ship/libc++abi.so* ${DSP_LIBRARY_PATH}
	adb push ${DSP_DIR}/ship/libritrace_skel.so ${DSP_LIBRARY_PATH}
	adb push ${DSP_DIR}/ship/libqprintf.so ${DSP_LIBRARY_PATH}
	adb push ${DSP_DIR}/ship/libdsp_rpc_skel.so ${DSP_LIBRARY_PATH}
	adb shell echo "0x1f > ${DSP_LIBRARY_PATH}/${BIN_NAME}.farf"
	;;
upload-data)
	adb wait-for-device root
	adb remount
	adb shell mkdir -p /data/local/tmp
	adb push test_data/${DATASET} /data/local/tmp/
	;;
download-data)
	wget "ftp://ftp.irisa.fr/local/texmex/corpus/siftsmall.tar.gz" -O test_data/siftsmall.tar.gz
	tar -xvf test_data/siftsmall.tar.gz -C test_data/
	wget "ftp://ftp.irisa.fr/local/texmex/corpus/sift.tar.gz" -O test_data/sift.tar.gz
	tar -xvf test_data/sift.tar.gz -C test_data/
	wget "ftp://ftp.irisa.fr/local/texmex/corpus/gist.tar.gz" -O test_data/gist.tar.gz
	tar -xvf test_data/gist.tar.gz -C test_data/
	;;
device)
	adb logcat -c
	adb shell "export LD_LIBRARY_PATH=/vendor/lib64/ EXE_DIR=/vendor/bin/ ADSP_LIBRARY_PATH=/vendor/lib/rfsa/dsp/sdk\;/vendor/lib/rfsa/adsp/; DSP_LIBRARY_PATH=${DSP_LIBRARY_PATH}; /vendor/bin/${BIN_NAME} ${DATASET} ${EXPERIMENT}"
	;;
benchmark)
	for i in $(seq 1 10); do
		adb logcat -c
		adb shell "export LD_LIBRARY_PATH=/vendor/lib64/ EXE_DIR=/vendor/bin/ DSP_LIBRARY_PATH=${DSP_LIBRARY_PATH}; /vendor/bin/${BIN_NAME} ${DATASET} ${EXPERIMENT}"
	done
	;;
sim)
    cd ${DSP_DIR}/
    SIM_CMDLINE=$(cat sim_cmd_line.txt)
	SIM_ARGS="${DATASET} ${EXPERIMENT}"
	SIM_CMDLINE=$(echo ${SIM_CMDLINE} | sed "s/<cmd_args>/${SIM_ARGS}/")
    echo "Running sim with command line: ${SIM_CMDLINE}"
    exec ${SIM_CMDLINE}
    cd ..
    ;;
log)
	adb logcat -d -s "${BIN_NAME}:*" "adsprpc:*" "cdsprpcd:*"
	;;
debug)
	cd ${DSP_DIR}/
	export LLDB_HEXAGON_BOOTER_PATH=$HEXAGON_SDK_ROOT/rtos/qurt/computev73/sdksim_bin/runelf.pbn
	DEBUGGER_CMDLINE=$(cat debugger_cmd_line.txt)
	DEBUGGER_ARGS="${DATASET} ${EXPERIMENT}"
	DEBUGGER_CMDLINE=$(echo ${DEBUGGER_CMDLINE} | sed "s/<cmd_args>/${DEBUGGER_ARGS}/")
	echo "Running debugger with command line: ${DEBUGGER_CMDLINE}"
	eval ${DEBUGGER_CMDLINE}
	cd ..
	;;
watch)
	adb logcat -s "${BIN_NAME}:*" "adsprpc:*" "cdsprpcd:*"
	;;
trace)
	rm -rf itrace_results
	adb pull /data/local/tmp/itrace_results
	adb shell rm -rf /data/local/tmp/itrace_results
	;;
profile)
	if [ ! -d "profile_bins" ]; then
		mkdir profile_bins
		adb shell mkdir -p /vendor/bin/image
		adb shell cp -rf /vendor/firmware_mnt/image/cdsp* /vendor/bin/image/
		adb pull /vendor/dsp/cdsp/fastrpc_shell_3 profile_bins/
		adb pull /vendor/dsp/cdsp/libsysmondomain_skel.so profile_bins/
		adb pull /vendor/bin/image profile_bins/
	fi
	if conda info --envs | grep -q "hexta"; then
		echo "Hexagon Trace Analyzer environment exists"
	else
		conda create -n hexta python=3.11
	fi
	adb shell "echo 1 > /sys/bus/coresight/reset_source_sink"
	adb shell ls /sys/bus/coresight/devices/coresight-tmc-etr/buffer_size
	adb shell "echo 0x400000 > /sys/bus/coresight/devices/coresight-tmc-etr/buffer_size"
	echo -n "Updated Buffer Size: " && adb shell "cat /sys/bus/coresight/devices/coresight-tmc-etr/buffer_size"
	adb shell "echo 0 > /sys/bus/coresight/devices/coresight-stm/hwevent_enable"
	adb shell "echo mem > /sys/bus/coresight/devices/coresight-tmc-etr/out_mode"
	adb shell "echo 1 > /sys/bus/coresight/devices/coresight-tmc-etr/enable_sink"
	adb shell "echo 1 > /sys/bus/coresight/devices/coresight-turing-etm0/enable_source"
	adb shell setprop vendor.fastrpc.process.attrs 17
	adb shell /data/local/tmp/sysMonApp etmTrace --command etm --q6 CDSP --etmType ca_pc
	./run.sh device ${DATASET} ${EXPERIMENT}
	adb shell "cat /dev/coresight-tmc-etr > /data/local/tmp/trace.bin"
	adb pull /data/local/tmp/trace.bin $DSP_DIR/trace.bin
	python trace_config_gen.py
	conda run --live-stream -n hexta $HEXAGON_SDK_ROOT/tools/debug/hexagon-trace-analyzer/hexagon-trace-analyzer $DSP_DIR/trace_config.json ./trace_results $DSP_DIR/trace.bin
	;;
disassemble-android)
	FILE=$2
	$HEXAGON_SDK_ROOT/tools/android-ndk-r25c/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-objdump --no-show-raw-insn --disassemble --demangle $HLOS_DIR/CMakeFiles/${BIN_NAME}_device.dir/${FILE}.o > $HLOS_DIR/disassembly.asm
	;;
disassemble-dsp)
	FILE=$2
	$HEXAGON_TOOLS_ROOT/Tools/bin/hexagon-llvm-objdump --mv73 --mhvx --mhvx-ieee-fp --no-show-raw-insn --disassemble --demangle --source $DSP_DIR/CMakeFiles/${BIN_NAME}_skel.dir/${FILE}.obj > $DSP_DIR/disassembly.asm
esac
