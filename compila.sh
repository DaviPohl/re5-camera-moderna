#!/usr/bin/env bash
# compila no Linux (clang, lld, llvm e os headers do wine) -> pronto/
set -e; cd "$(dirname "$0")"; O=$(mktemp -d); trap 'rm -rf "$O"' EXIT; mkdir -p pronto/opcional
CF="-target i686-pc-windows-msvc -ffreestanding -fno-builtin -fno-stack-protector -O1 -msse2 -Wall -Wno-ignored-attributes -I/usr/include/wine/windows -I/usr/include/wine -I/usr/include/wine/msvcrt"
L="lld-link /machine:x86 /nodefaultlib /Brepro"
for d in src opcional; do for l in kernel32 user32; do llvm-dlltool -m i386 -k -d $d/$l.def -l $O/$d-$l.lib; done; done
clang $CF -c src/dinput8.c -o $O/d.o; clang $CF -c opcional/lancador.c -o $O/l.o
$L /dll /entry:DllMain /def:src/dinput8.def /out:$O/dinput8.dll $O/d.o $O/src-kernel32.lib $O/src-user32.lib
$L /subsystem:windows /entry:inicio /out:$O/Launcher.exe $O/l.o $O/opcional-kernel32.lib $O/opcional-user32.lib
cp $O/dinput8.dll pronto/; cp $O/Launcher.exe pronto/opcional/; ls -l pronto pronto/opcional
