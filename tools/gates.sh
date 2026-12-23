#!/bin/bash
# gates.sh "<missions>": every search gate of these missions, both sides (bot=15, step "gates")
for m in $1; do echo "=== $m"; bash "$(dirname "$0")/play.sh" "gates_$m" "$m" 1 50 'gates; done' 2>&1 | grep -aE "play gate|BUILD|error|exception" | sed 's/.*play gate/gate/' | cut -c1-260; done
