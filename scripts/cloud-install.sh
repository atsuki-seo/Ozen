#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

# Idempotent Cloud install. Safe to run twice on a prepared disk.

set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

export PATH="/usr/local/bin:$HOME/.local/bin:$PATH"
if [ -x /usr/local/ozen-venv/bin/python3 ]; then
  export PATH="/usr/local/ozen-venv/bin:$PATH"
fi

# The Cloud VM's default user.email is not on scripts/email-allowed.txt.
git config --local user.name "atsuki.seo"
git config --local user.email "146819854+atsuki-seo@users.noreply.github.com"

start=$(date +%s)
scripts/setup.sh
scripts/build-plain.sh HEAD build/cloud
scripts/goals.sh --lint
if command -v clang >/dev/null 2>&1 && command -v cmake >/dev/null 2>&1; then
  if git rev-parse -q --verify origin/main >/dev/null && [ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ]; then
    echo "cloud-install: skip --push-local (HEAD is origin/main, so origin/main..HEAD examines nothing)"
  else
    scripts/goals.sh --push-local
  fi
else
  echo "cloud-install: skip --push-local (clang or cmake missing)"
fi
echo "cloud-install: $(( $(date +%s) - start )) s"
