import os
import json
import subprocess
import re
import glob
import pathlib

BUILD = os.getenv('BUILD', 'ReleaseG')
DSP_ARCH = os.getenv('DSP_ARCH', 'v73')
TOOLS_VERSION = os.getenv('TOOLS_VERSION', 'v87')
TOOLS_ROOT = os.getenv('DEFAULT_HEXAGON_TOOLS_ROOT', '/tmp')

template = {
    'LLVM_TOOLS_PATH': '',
    'elfs': [],
    'ver': DSP_ARCH,
}

def run_cmd(cmd):
    return subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE).stdout.read()

details = run_cmd('adb wait-for-device shell /data/local/tmp/sysMonApp etmTrace --command dll --q6 cdsp').decode('utf-8')
llvm_tools_path = f'{TOOLS_ROOT}/Tools/bin/'
elfs = {}

bins_available = glob.glob('profile_bins/*') + glob.glob(f'hexagon_{BUILD}_tool{TOOLS_VERSION}_{DSP_ARCH}/ship/*')
bins_available = {pathlib.Path(x).name: x for x in bins_available}

for elf_name, asid, load_address in zip(re.findall(r'ELF_NAME = (.*)', details), re.findall(r'ASID = (.*)', details), re.findall(r'LOAD_ADDRESS = (.*)', details)):
    if elf_name.replace('./', '') in bins_available:
        elf_name = bins_available[elf_name.replace('./', '')]
    else:
        print(f'ELF {elf_name} not found in available bins')
        continue
    elfs[elf_name] = {
        'offset': load_address,
        'asid': int(asid, 16)
    }

template['LLVM_TOOLS_PATH'] = llvm_tools_path
template['elfs'] = [{'elf': k, **v} for k, v in elfs.items()]

with open(f'hexagon_{BUILD}_tool{TOOLS_VERSION}_{DSP_ARCH}/trace_config.json', 'w') as f:
    json.dump(template, f, indent=4)