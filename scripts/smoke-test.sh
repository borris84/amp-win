#!/bin/bash
# Starts Ampersand.exe with a new settings file, checks that it opens its IAX
# port and that its web page answers, then stops it. (A build machine has no
# sound devices, so that part isn't tested.)
#
#   scripts/smoke-test.sh <Ampersand.exe>
set -uo pipefail
EXE=$1
DIR=$(mktemp -d)
LOG=$DIR/log.txt
PORT=8089

"$EXE" --version || { echo "FAIL: --version"; exit 1; }

"$EXE" --config "$DIR/amp-win.json" --httpport $PORT --iaxport 4599 > "$LOG" 2>&1 &
PID=$!

ok=0
for i in $(seq 1 30); do
    if curl -fs -o "$DIR/index.html" http://127.0.0.1:$PORT/; then ok=1; break; fi
    kill -0 $PID 2>/dev/null || break
    sleep 1
done
sleep 2

kill $PID 2>/dev/null
taskkill //F //IM "$(basename "$EXE")" > /dev/null 2>&1 || true

echo "----- log -----"
cat "$LOG"
echo "---------------"

fail=0
[ $ok = 1 ] && grep -qi "<html" "$DIR/index.html" && echo "ok: the web page answers" || { echo "FAIL: the web page"; fail=1; }
grep -q "Opened IAX connection on port 4599" "$LOG" && echo "ok: IAX port open" || { echo "FAIL: IAX port"; fail=1; }
[ -f "$DIR/amp-win.json" ] && echo "ok: settings file made" || { echo "FAIL: settings file"; fail=1; }
exit $fail
