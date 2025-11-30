# Edge Vector Database on QIDK

## Prerequisites

* Hexagon SDK 6.1
* `jq` tool

## Running the scripts

* Setup Hexagon env: `export <path_to_hexagon_sdk>/setup_sdk_env.source` (preferably put it in .bashrc)
* Go to the implementation directory. Example: `cd brute_force`
* Set DSP Arch: `export DSP_ARCH=v73` (v73 for HDK8550, v75 for HDK8650)
* Setup the Hexagon tools version. Check `echo $DEFAULT_HEXAGON_TOOLS_ROOT`. The version number is vXY if the directory is X.Y.Z (for example directory 8.8.6 will be version v88).
* `export TOOLS_VERSION=v88` (replace with version from above step)
* `./build.sh`
* `./run.sh download-data` and `./run.sh upload-data` (only once)
* `./run.sh upload`
* `./run.sh <device|sim> <dataset> <experiment_name>`. Example: `./run.sh device sift dsp_indexing_threaded_hvx`.
* There are other scripts for tracing, profiling, debugging and disassembly.
