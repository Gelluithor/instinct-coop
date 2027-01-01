#!/bin/bash
# lbuild.sh [lin|win] - preklad launcheru
T=$(cd "$(dirname "$0")/.." && pwd); [ -f $T/toolchain/env.sh ] && . $T/toolchain/env.sh; export PATH=$CARGO_HOME/bin:$T/toolchain/zig:$PATH ZIG_GLOBAL_CACHE_DIR=$T/toolchain/zigcache CARGO_BUILD_JOBS=3; cd $T/launcher; cp $T/src/build/ogg.dll assets/ogg.dll
N="nice -n 19 taskset -c ${CPUS:-8-10}"
[ "$1" != win ] && CARGO_TARGET_DIR=target-zig $N cargo zigbuild --release --target x86_64-unknown-linux-gnu.2.31 2>&1 | grep -E '^(error|warning)|-->|Finished'
[ "$1" != lin ] && CARGO_TARGET_DIR=target-win $N cargo build --release --target x86_64-pc-windows-gnullvm 2>&1 | grep -E '^(error|warning)|-->|Finished'
true
