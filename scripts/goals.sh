#!/usr/bin/env bash
# SPDX-License-Identifier: MIT OR Apache-2.0
exec python3 -B "$(dirname "$0")/goals.py" "$@"
