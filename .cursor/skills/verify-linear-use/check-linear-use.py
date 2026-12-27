#!/usr/bin/env python3
"""Bounded exhaustive check of Ozen linear use against the real compiler."""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

# Each case is a complete recipe. `lin` is the set of LIN codes the compiler must report.
# Other diagnostics (SAF001, SCH009) are ignored: they are outside this property.
CASES: list[tuple[str, str, frozenset[str]]] = [
    (
        "unused-rice",
        """recipe r {
  ingredients { rice: 300 g }
}
""",
        frozenset({"LIN006"}),
    ),
    (
        "wash-as-result",
        """recipe r {
  ingredients { rice: 300 g }
  let washed = rice |> wash
}
""",
        frozenset(),
    ),
    (
        "wash-discard",
        """recipe r {
  ingredients { rice: 300 g }
  let washed = rice |> wash
  discard(washed)
}
""",
        frozenset(),
    ),
    (
        "wash-store",
        """recipe r {
  ingredients { rice: 300 g }
  let washed = rice |> wash
  store(washed)
}
""",
        frozenset(),
    ),
    (
        "wash-rice-twice",
        """recipe r {
  ingredients { rice: 300 g }
  let a = rice |> wash
  discard(a)
  let b = rice |> wash
  discard(b)
}
""",
        frozenset({"LIN001"}),
    ),
    (
        "discard-washed-twice",
        """recipe r {
  ingredients { rice: 300 g }
  let washed = rice |> wash
  discard(washed)
  discard(washed)
}
""",
        frozenset({"LIN001"}),
    ),
    (
        "list-washed-twice",
        """recipe r {
  ingredients { rice: 300 g }
  let washed = rice |> wash
  let both = [washed, washed]
  discard(both)
}
""",
        frozenset({"LIN001"}),
    ),
    (
        "half-rest-unended",
        """recipe r {
  ingredients { rice: 300 g }
  let half = rice / 2
  let washed = wash(half)
  discard(washed)
}
""",
        frozenset({"LIN006"}),
    ),
    (
        "half-and-half",
        """recipe r {
  ingredients { rice: 300 g }
  let half = rice / 2
  let rest = rice / 2
  let a = wash(half)
  let b = wash(rest)
  discard(a)
  discard(b)
}
""",
        frozenset(),
    ),
    (
        "half-thrice",
        """recipe r {
  ingredients { rice: 300 g }
  let a = rice / 2
  let b = rice / 2
  let c = rice / 2
  discard(a)
  discard(b)
  discard(c)
}
""",
        frozenset({"LIN002"}),
    ),
    (
        "two-unused",
        """recipe r {
  ingredients {
    rice: 300 g
    water: 300 ml
  }
}
""",
        frozenset({"LIN006"}),
    ),
    (
        "two-use-rice-only",
        """recipe r {
  ingredients {
    rice: 300 g
    water: 300 ml
  }
  let washed = rice |> wash
  discard(washed)
}
""",
        frozenset({"LIN006"}),
    ),
    (
        "two-use-water-only",
        """recipe r {
  ingredients {
    rice: 300 g
    water: 300 ml
  }
  let boiled = water |> boilWater
  discard(boiled)
}
""",
        frozenset({"LIN006"}),
    ),
    (
        "two-use-both",
        """recipe r {
  ingredients {
    rice: 300 g
    water: 300 ml
  }
  let washed = rice |> wash
  let boiled = water |> boilWater
  discard(washed)
  discard(boiled)
}
""",
        frozenset(),
    ),
    (
        "two-rice-twice-water-once",
        """recipe r {
  ingredients {
    rice: 300 g
    water: 300 ml
  }
  let a = rice |> wash
  discard(a)
  let b = rice |> wash
  discard(b)
  let boiled = water |> boilWater
  discard(boiled)
}
""",
        frozenset({"LIN001"}),
    ),
    (
        "water-twice",
        """recipe r {
  ingredients { water: 300 ml }
  let a = water |> boilWater
  discard(a)
  let b = water |> boilWater
  discard(b)
}
""",
        frozenset({"LIN001"}),
    ),
]


def lin_codes(payload: dict) -> frozenset[str]:
    codes = set()
    for d in payload.get("diagnostics", []):
        code = d.get("code", "")
        if code.startswith("LIN"):
            codes.add(code)
    return frozenset(codes)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--ozen", required=True)
    args = parser.parse_args()
    ozen = os.path.abspath(args.ozen)
    failed = 0
    with tempfile.TemporaryDirectory(prefix="ozen-linear-") as tmp:
        tmp_path = Path(tmp)
        for name, source, want in CASES:
            path = tmp_path / f"{name}.ozen"
            path.write_text(source)
            proc = subprocess.run(
                [ozen, "check", "--format", "json", str(path)],
                text=True,
                capture_output=True,
            )
            if proc.returncode not in (0, 1):
                print(f"finding: {name}: ozen exit {proc.returncode}: {proc.stderr}", file=sys.stderr)
                failed += 1
                continue
            try:
                payload = json.loads(proc.stdout)
            except json.JSONDecodeError as exc:
                print(f"finding: {name}: JSON: {exc}: {proc.stdout[:200]}", file=sys.stderr)
                failed += 1
                continue
            got = lin_codes(payload)
            if got != want:
                print(
                    f"finding: {name}: want LIN {sorted(want) or '{}'} got {sorted(got) or '{}'}",
                    file=sys.stderr,
                )
                print(proc.stdout, file=sys.stderr)
                failed += 1
    print(f"linear-use: {len(CASES)} cases, {failed} findings")
    return 0 if failed == 0 and CASES else 1


if __name__ == "__main__":
    sys.exit(main())
