#!/bin/bash
# Builds the macOS plugin and its tests. Works on a Mac (Xcode command line tools) and, with ZIG set to the Zig compiler, on Windows and Linux.
# Set AESDK and PRSDK to the Examples folders of Adobe's macOS SDKs. Needs Node.
set -e
cd "$(dirname "$0")"
[ -f "$AESDK/Headers/AE_Effect.h" ] && [ -f "$PRSDK/Headers/PrSDKGPUFilter.h" ] || { echo "Set AESDK and PRSDK first."; exit 1; }
FLAGS="-O2 -g0 -fno-math-errno -ffp-contract=off -fvisibility=hidden -Wno-multichar -Wno-pragma-pack -Wno-unknown-pragmas -Wno-deprecated-declarations"
one() {  # one <arch>
  local o=build/mac/$1 cpu cc cxx; [ $1 = arm64 ] || cpu=-msse4.1  # every Mac that runs macOS 12 has it
  mkdir -p "$o"
  if [ -n "$ZIG" ]; then local t=${1/arm64/aarch64}-macos.12.0; cc=("$ZIG" cc -target $t $cpu -Imac/shim); cxx=("$ZIG" c++ -target $t $cpu -Imac/shim); else cc=(clang -arch $1 -mmacosx-version-min=12.0 $cpu); cxx=(clang++ -arch $1 -mmacosx-version-min=12.0 $cpu); fi
  local ae=(-I"$AESDK/Headers" -I"$AESDK/Headers/SP" -I"$AESDK/Util" -I"$AESDK/Resources") pr=(-I"$PRSDK/Headers" -I"$AESDK/Headers/SP" -I"$AESDK/Headers")
  "${cxx[@]}" -std=c++17 $FLAGS -c oe_core.cpp -o $o/oe_core.o & "${cxx[@]}" -std=c++17 $FLAGS -c oe_cl.cpp -o $o/oe_cl.o &
  "${cxx[@]}" -std=c++17 $FLAGS "${pr[@]}" -c OpenEmulationGPU.cpp -o $o/gpu.o & "${cxx[@]}" -std=c++17 $FLAGS "${ae[@]}" -c OpenEmulation.cpp -o $o/effect.o &
  "${cc[@]}" $FLAGS "${ae[@]}" -c "$AESDK/Util/AEFX_SuiteHelper.c" -o $o/suites.o &
  "${cxx[@]}" -std=c++17 $FLAGS "${ae[@]}" -c host_test.cpp -o $o/host_test.o & "${cxx[@]}" -std=c++17 $FLAGS "${pr[@]}" -c gpu_host_test.cpp -o $o/gpu_host_test.o &
  "${cxx[@]}" -std=c++17 $FLAGS -c gpu_test.cpp -o $o/gpu_test.o & "${cxx[@]}" -std=c++17 $FLAGS -fvisibility-global-new-delete=force-hidden -c mac/memory.cpp -o $o/memory.o &
  local bad=0 p; for p in $(jobs -p); do wait $p || bad=1; done; [ $bad = 0 ] || return 1
  "${cxx[@]}" -s -dynamiclib -Wl,-install_name,@rpath/OpenEmulation $o/effect.o $o/gpu.o $o/oe_core.o $o/oe_cl.o $o/suites.o $o/memory.o -o $o/OpenEmulation
  "${cxx[@]}" -s $o/host_test.o -o $o/host_test; "${cxx[@]}" -s $o/gpu_host_test.o $o/oe_core.o -o $o/gpu_host_test; "${cxx[@]}" -s $o/gpu_test.o $o/oe_core.o $o/oe_cl.o -o $o/gpu_test
}
one arm64 & A=$!; one x86_64 & B=$!; wait $A; wait $B
node mac/package.mjs build/mac/arm64/OpenEmulation build/mac/x86_64/OpenEmulation build/mac
if [ "$(uname)" = Darwin ]; then codesign --force -s - build/mac/OpenEmulation.plugin; fi
echo "Built build/mac/OpenEmulation.plugin"
