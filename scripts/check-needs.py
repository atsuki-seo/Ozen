#!/usr/bin/env python3
# SPDX-License-Identifier: MIT OR Apache-2.0
import json
import os
import sys


def main():
    text = os.environ.get("NEEDS", "").strip()
    try:
        needs = json.loads(text) if text else {}
    except ValueError:
        print("needs: the input is not JSON")
        return 1
    if not isinstance(needs, dict) or not needs:
        print("needs: no input")
        return 1
    bad = [(job, (v or {}).get("result", "unknown")) for job, v in sorted(needs.items())
           if (v or {}).get("result") != "success"]
    for job, result in bad:
        print("needs: %s: %s" % (job, result))
    if bad:
        return 1
    print("needs: %d jobs, all succeeded" % len(needs))
    return 0


if __name__ == "__main__":
    sys.exit(main())
