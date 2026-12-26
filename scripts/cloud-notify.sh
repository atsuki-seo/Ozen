#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

# Post one heartbeat line to Discord. The webhook URL is OZEN_DISCORD_WEBHOOK.
# The URL is not in this repository.

set -euo pipefail

usage() { echo "usage: $0 never-ran|did-nothing|failed|succeeded TEXT" >&2; exit 2; }

[ $# -eq 2 ] || usage
kind=$1
text=$2
case "$kind" in
  never-ran|did-nothing|failed|succeeded) ;;
  *) usage ;;
esac
[ -n "$text" ] || usage

url=${OZEN_DISCORD_WEBHOOK:-}
if [ -z "$url" ] && [ -f "${HOME}/.config/ozen/discord-webhook" ]; then
  url=$(tr -d '\r\n' < "${HOME}/.config/ozen/discord-webhook")
fi
[ -n "$url" ] || { echo "notify: unknown: webhook unset" >&2; exit 1; }

allow_local=${OZEN_NOTIFY_ALLOW_LOCAL:-}
python3 -B -c '
import json, os, sys, urllib.error, urllib.request
url, kind, text, allow_local = sys.argv[1:5]
ok = url.startswith("https://discord.com/api/webhooks/") or url.startswith("https://discordapp.com/api/webhooks/")
if allow_local == "1" and (url.startswith("http://127.0.0.1:") or url.startswith("http://localhost:")):
    ok = True
if not ok:
    print("notify: unknown: webhook is not a Discord webhook URL", file=sys.stderr)
    sys.exit(1)
body = json.dumps({"content": "ozen cloud %s: %s" % (kind, text)}).encode()
req = urllib.request.Request(url, data=body, headers={"Content-Type": "application/json", "User-Agent": "ozen-cloud-notify"}, method="POST")
try:
    with urllib.request.urlopen(req, timeout=20) as resp:
        code = resp.getcode()
except urllib.error.HTTPError as e:
    print("notify: unknown: Discord HTTP %s" % e.code, file=sys.stderr)
    sys.exit(1)
except Exception as e:
    print("notify: unknown: %s" % e.__class__.__name__, file=sys.stderr)
    sys.exit(1)
if code not in (200, 204):
    print("notify: unknown: Discord HTTP %s" % code, file=sys.stderr)
    sys.exit(1)
print("notify: posted %s" % kind)
' "$url" "$kind" "$text" "$allow_local"
