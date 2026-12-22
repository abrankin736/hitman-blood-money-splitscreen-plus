#!/bin/bash
# gh.sh import            : import + analyse the unpacked image
# gh.sh dec <out> <addr>.. : decompile functions (needs the import first)
export JAVA_HOME="C:\\Program Files\\Java\\jdk-21"; export MSYS2_ARG_CONV_EXCL='*'
G='E:\Programs\ghidra_12.1.2_PUBLIC\support\analyzeHeadless.bat'
W='C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out'
S='E:\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\tools\ghidra'
if [ "$1" = import ]; then "$G" "$W\\ghidra" hbm -import "$W\\dump\\hbm_unpacked.exe" -overwrite -max-cpu 6
else shift; o="$1"; shift; "$G" "$W\\ghidra" hbm -process hbm_unpacked.exe -noanalysis -readOnly -scriptPath "$S" -postScript Decomp.java "$W\\dump\\$o" "$@"; fi
