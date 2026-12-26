#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
notify="$here/cloud-notify.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"; [ -n "${server_pid:-}" ] && kill "$server_pid" 2>/dev/null || true' EXIT
cases=0
failed=0

python3 -B -c '
import http.server, os, sys
work = sys.argv[1]
class H(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        n = int(self.headers.get("Content-Length", "0"))
        open(os.path.join(work, "body"), "wb").write(self.rfile.read(n))
        self.send_response(204)
        self.end_headers()
    def log_message(self, *args):
        pass
httpd = http.server.HTTPServer(("127.0.0.1", 0), H)
open(os.path.join(work, "port"), "w").write(str(httpd.server_address[1]))
httpd.serve_forever()
' "$work" &
server_pid=$!
for _ in 1 2 3 4 5 6 7 8 9 10; do
  [ -s "$work/port" ] && break
  sleep 0.1
done
[ -s "$work/port" ] || { echo "FAIL: local server did not start" >&2; exit 1; }
port=$(cat "$work/port")

expect() {
  local name=$1 want_status=$2 want_re=$3
  shift 3
  local out st
  cases=$((cases + 1))
  out=$("$@" 2>&1)
  st=$?
  if [ "$st" -ne "$want_status" ] || ! grep -qE -- "$want_re" <<< "$out"; then
    echo "FAIL $name: status $st (want $want_status), want /$want_re/ in '$out'" >&2
    failed=$((failed + 1))
  fi
}

expect empty-input 2 'usage:' "$notify"
expect missing-webhook 1 'webhook unset' env -u OZEN_DISCORD_WEBHOOK HOME="$work/no-home" "$notify" succeeded ping
expect bad-kind 2 'usage:' env OZEN_DISCORD_WEBHOOK="http://127.0.0.1:$port/hook" OZEN_NOTIFY_ALLOW_LOCAL=1 "$notify" other ping
expect reject-http 1 'not a Discord webhook URL' env OZEN_DISCORD_WEBHOOK="http://127.0.0.1:$port/hook" "$notify" succeeded ping

: > "$work/body"
expect posted 0 '^notify: posted succeeded$' env OZEN_DISCORD_WEBHOOK="http://127.0.0.1:$port/hook" OZEN_NOTIFY_ALLOW_LOCAL=1 "$notify" succeeded 'unit ping'
if ! grep -q 'ozen cloud succeeded: unit ping' "$work/body"; then
  echo "FAIL posted-body: $(cat "$work/body")" >&2
  failed=$((failed + 1))
fi
cases=$((cases + 1))

if grep -qE 'discord(app)?\.com/api/webhooks/[0-9]+/' "$notify" "$here/test-cloud-notify.sh"; then
  echo "FAIL tracked-webhook: a webhook URL is in the notify scripts" >&2
  failed=$((failed + 1))
fi
cases=$((cases + 1))

echo "test-cloud-notify: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
