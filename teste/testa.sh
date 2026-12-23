#!/usr/bin/env bash
# RE5 de mentira nos mesmos enderecos, sem janela.  testa.sh = 27 cenarios;  testa.sh real = a dinput8.dll pronta
set -e; cd "$(dirname "$0")"; O=$(mktemp -d); trap 'WINEPREFIX=$O/pfx wineserver -k 2>/dev/null; rm -rf "$O"' EXIT
CF="-target i686-pc-windows-msvc -ffreestanding -fno-builtin -fno-stack-protector -O1 -msse2 -I/usr/include/wine/windows -I/usr/include/wine -I/usr/include/wine/msvcrt"
llvm-dlltool -m i386 -k -d ../src/kernel32.def -l $O/kd.lib; llvm-dlltool -m i386 -k -d ../src/user32.def -l $O/ud.lib
llvm-dlltool -m i386 -d msvcrt.def -l $O/m.lib; llvm-dlltool -m i386 -k -d k32s.def -l $O/k.lib
clang $CF -w -mstack-probe-size=999999 -c sim.c -o $O/sim.o
lld-link /subsystem:console /machine:x86 /nodefaultlib /entry:entra /base:0x400000 /fixed /out:$O/sim.exe $O/sim.o $O/k.lib $O/m.lib
if [ "$1" = real ]; then cp ../pronto/dinput8.dll $O/; V='dinput8=n,b;mscoree,mshtml='; else
  clang $CF -DTESTE -c ../src/camera.c -o $O/c.o; V='mscoree,mshtml='
  lld-link /dll /machine:x86 /nodefaultlib /entry:DllMain /def:camera_teste.def /out:$O/camera_teste.dll $O/c.o $O/kd.lib $O/ud.lib; fi
cd $O; unset DISPLAY WAYLAND_DISPLAY; r=0; WINEPREFIX=$O/pfx WINEDEBUG=-all WINEDLLOVERRIDES="$V" timeout 110 wine sim.exe 2>/dev/null || r=$?
[ -f camera-moderna.ini ] && { echo "-- camera-moderna.ini"; cat camera-moderna.ini; }; ls; exit $r
