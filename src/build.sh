#!/bin/bash
set -e
cd "$(dirname "$0")"; T=$(cd .. && pwd); O=build; mkdir -p $O
mk(){ { echo "LIBRARY $1"; echo EXPORTS; shift; printf '%s\n' "$@"; } > $O/x.def; llvm-dlltool -k -m i386 -d $O/x.def -l $O/$L.lib; }
L=k32 mk KERNEL32.dll CreateFileA@28 WriteFile@20 GetTickCount@0 GetSystemInfo@4 GetModuleHandleA@4 VirtualProtect@16 VirtualAlloc@16 VirtualFree@12 LoadLibraryA@4 FlushInstructionCache@12 GetCurrentProcess@0 GetCurrentThreadId@0 VirtualQuery@12 AddVectoredExceptionHandler@8 GetModuleFileNameA@12 GetEnvironmentVariableA@12 GetProcAddress@8 CreateThread@24 Sleep@4 SuspendThread@4 ResumeThread@4 GetThreadContext@8 OpenThread@12 GetProcessHeap@0 GetCurrentProcessId@0 HeapAlloc@12 HeapReAlloc@16 HeapFree@12
L=u32 mk USER32.dll wvsprintfA@12 GetAsyncKeyState@4 GetForegroundWindow@0 GetWindowThreadProcessId@8
[ -f $O/ogg_orig.dll ] || cp $T/host/ogg.dll $O/ogg_orig.dll
clang --target=i686-pc-windows-msvc -O1 -fno-stack-protector -fno-builtin -mno-sse $DEF -Wno-everything -Werror=implicit-function-declaration -c coop.c -o $O/coop.obj
clang --target=i686-pc-windows-msvc -O2 -fno-stack-protector -fno-builtin -mno-sse -mno-stack-arg-probe -Wno-everything -nostdlibinc -Iinc -c video.c -o $O/video.obj
EX=$(objdump -p $O/ogg_orig.dll | sed -n '/Ordinal\/Name Pointer/,/^$/p' | awk '/base\[/{print "/export:"$NF"=ogg_orig."$NF}')
lld-link /nologo /dll /machine:x86 /safeseh:no /nodefaultlib /entry:DllMain@12 /base:0x20000000 /out:$O/ogg.dll $O/coop.obj $O/video.obj $O/k32.lib $O/u32.lib $EX
for i in host client client3 client4; do [ -d $T/$i ] || continue; cp $O/ogg_orig.dll $T/$i/ogg_orig.dll; cp --remove-destination $O/ogg.dll $T/$i/ogg.dll; done
echo built
for i in host client client3 client4; do [ -d $T/$i ] || continue; for p in engine instinct; do [ -d lua/$p ] && cp -r --remove-destination lua/$p/. $T/$i/gameres/scripts/$p/; done; done; true
