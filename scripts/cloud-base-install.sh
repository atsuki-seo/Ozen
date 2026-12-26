#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0

# Idempotent Cloud baseInstall. Pins follow .github/workflows/ci.yml and toolchain.txt.
# Do not install clang from apt.

set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
cd "$root"

pin() { awk -v n="$1" '$1 == n { print $2 }' toolchain.txt; }

need_cmd() { command -v "$1" >/dev/null 2>&1; }

export DEBIAN_FRONTEND=noninteractive
sudo apt-get update -qq
sudo apt-get install -y -qq build-essential git curl ca-certificates python3 python3-venv python3-pip pipx unzip xz-utils gnupg

if ! need_cmd gh; then
  sudo mkdir -p -m 755 /etc/apt/keyrings
  curl -fsSL https://cli.github.com/packages/githubcli-archive-keyring.gpg | sudo tee /etc/apt/keyrings/githubcli-archive-keyring.gpg >/dev/null
  sudo chmod go+r /etc/apt/keyrings/githubcli-archive-keyring.gpg
  echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/githubcli-archive-keyring.gpg] https://cli.github.com/packages stable main" | sudo tee /etc/apt/sources.list.d/github-cli.list >/dev/null
  sudo apt-get update -qq
  sudo apt-get install -y -qq gh
fi

swift=6.2.3
swift_dir=/usr/local/swift-$swift
if [ ! -x "$swift_dir/usr/bin/clang" ]; then
  tmp=$(mktemp -d)
  curl -fsSL "https://download.swift.org/swift-$swift-release/ubuntu2404/swift-$swift-RELEASE/swift-$swift-RELEASE-ubuntu24.04.tar.gz" \
    | tar xz -C "$tmp"
  sudo rm -rf "$swift_dir"
  sudo mv "$tmp/swift-$swift-RELEASE-ubuntu24.04" "$swift_dir"
  rm -rf "$tmp"
fi
sudo ln -sfn "$swift_dir/usr/bin/clang" /usr/local/bin/clang
sudo ln -sfn "$swift_dir/usr/bin/swift" /usr/local/bin/swift
sudo ln -sfn "$swift_dir/usr/bin/swiftc" /usr/local/bin/swiftc

want_cmake=$(pin cmake)
if ! need_cmd cmake || [ "$(cmake --version | sed -nE '1s/^cmake version ([0-9][0-9.]*).*/\1/p')" != "$want_cmake" ]; then
  pipx install --force "cmake==$want_cmake"
fi
if [ -x "$HOME/.local/bin/cmake" ]; then
  sudo ln -sfn "$HOME/.local/bin/cmake" /usr/local/bin/cmake
fi

want_node=$(pin node)
got_node=$(node --version 2>/dev/null | sed -nE 's/^v([0-9][0-9.]*)$/\1/p' || true)
if [ "$got_node" != "$want_node" ]; then
  tmp=$(mktemp -d)
  curl -fsSL "https://nodejs.org/dist/v$want_node/node-v$want_node-linux-x64.tar.xz" | tar xJ -C "$tmp"
  sudo rm -rf /usr/local/node
  sudo mv "$tmp/node-v$want_node-linux-x64" /usr/local/node
  rm -rf "$tmp"
  sudo ln -sfn /usr/local/node/bin/node /usr/local/bin/node
  sudo ln -sfn /usr/local/node/bin/npm /usr/local/bin/npm
  sudo ln -sfn /usr/local/node/bin/npx /usr/local/bin/npx
fi

venv=/usr/local/ozen-venv
if [ ! -x "$venv/bin/python3" ]; then
  sudo python3 -m venv "$venv"
fi
sudo "$venv/bin/pip" install -q "pyyaml==$(pin pyyaml)" "jsonschema==$(pin jsonschema)"
printf '%s\n' 'PATH="/usr/local/ozen-venv/bin:/usr/local/bin:/usr/bin:/bin"' | sudo tee /etc/environment >/dev/null
printf '%s\n' 'export PATH="/usr/local/ozen-venv/bin:/usr/local/bin:$PATH"' | sudo tee /etc/profile.d/ozen-cloud.sh >/dev/null

export PATH="/usr/local/ozen-venv/bin:/usr/local/bin:$PATH"
echo "cloud-base-install: gcc $(gcc -dumpfullversion) clang $(clang --version | sed -nE '1s/.*clang version ([0-9][0-9.]*).*/\1/p') cmake $(cmake --version | sed -nE '1s/^cmake version ([0-9][0-9.]*).*/\1/p') node $(node --version) python3 $(python3 -c 'import platform; print(platform.python_version())') gh $(gh --version | head -n 1)"
