#!/bin/bash
# usual short test: t.sh <run> <players> [seconds] [more settings] - quick start (sound engine on but mute, intro skipped), window may stay in the background
n="$1"; p="$2"; s="${3:-36}"; shift 3 2>/dev/null
TAIL="${TAIL:-0}" bash "$(dirname "$0")/br.sh" "$n" "$s" scene='M01\M01_main.gms' res=1280x720 mode=1 yaw=0 spawn=60 dx=120 dz=120 bot=2 turnlog=1 skip=1 background=1 freezeafter=15 DisableAudio=0 mute=1 shotMs=1500 shots=99 players="$p" "$@"
