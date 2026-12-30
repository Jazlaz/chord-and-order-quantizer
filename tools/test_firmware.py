"""Run the existing C++ logic and simulated-sketch tests from any directory."""
import os
from pathlib import Path
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
output = root / 'tmp' / 'quantizer-tests'
output.mkdir(parents=True, exist_ok=True)
compiler = os.environ.get('CXX') or shutil.which('g++') or shutil.which('clang++')
if not compiler:
    raise SystemExit('Install a C++11 compiler or set CXX to its executable path.')

for name in ['quantizer_logic_test', 'scale_presets_test', 'preset_firmware_test',
             'envelope_firmware_test', 'harmony_labels_test', 'cv_slide_test',
             'slide_firmware_test', 'clock_mode_firmware_test', 'output_calibration_test']:
    executable = output / (name + ('.exe' if os.name == 'nt' else ''))
    command = [compiler, '-std=c++11', '-O2', '-Itests/firmware_stubs',
               str(root / 'tests' / (name + '.cpp')), '-o', str(executable)]
    subprocess.run(command, cwd=root, check=True)
    subprocess.run([str(executable)], cwd=root, check=True)
