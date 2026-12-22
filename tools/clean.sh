#!/bin/bash
# drop declarations and noise from Ghidra output: clean.sh <file> [max lines per function]
grep -vE "^ +(int|float|uint|undefined|byte|char|bool|code|ushort|short|float10|void)[0-9]* [*a-zA-Z_0-9]*( ?\[[0-9]+\])*;$|^$|swi\(3\)|^/\*|\(\*pcVar[0-9]+\)\(\);" "$1" | cut -c1-140 | awk -v M="${2:-60}" '/^\/\/ ====/{n=0} {n++; if(n<=M) print}'
