# SPDX-License-Identifier: MIT OR Apache-2.0
"""Check that docs/prior-work.md states the current holding, preheat, TYP014 and heat meaning."""

import argparse
import json
import os
import subprocess
import sys
import tempfile

CLAIMS = {
    "nakabe2021-holding-resource": {
        "need": ["holding tool", "continues in that unit"],
        "forbid": ["does not reserve a tool after a step"],
    },
    "nakabe2021-holding-requirement": {
        "need": ["continues in the unit that holds its input"],
        "forbid": ["holding resources, which Ozen does not have"],
    },
    "nakabe2021-preparing-time": {
        "need": ["peel", "cut", "preheat", "no second preparation-time field"],
        "forbid": ["a separate preparation time before a step is not modeled"],
    },
    "nakabe2021-previous-task": {
        "need": ["Holding continuation", "no annotation that one arbitrary step"],
        "forbid": ["Ozen has no constraint that one step must start exactly when another ends"],
    },
    "tasse2008-put": {
        "need": ["holding tool keeps the food", "TYP014", "full map"],
        "forbid": ["does not track which container holds which food"],
    },
    "tasse2008-set": {
        "need": ["heat", "heated", "lid", "Gas", "IH"],
        "forbid": ["Appliance settings are not modeled"],
    },
}

HOLDING = """kitchen home {
  places { stove: IHStove { burners: 2 } }
  tools { pot: Pot { count: 2 } }
}
options today { cooks: 1 }
recipe stew {
  ingredients {
    water: 500 ml
    potato: 2 pcs
  }
  let peeled = potato |> peel
  let first = [water, peeled] |> simmer(20 min)
  let second = first |> simmer(5 min)
}
"""

PEEL_CUT = """kitchen home {
  places { counter: Counter }
  tools { peeler: Peeler, knife: Knife, board: CuttingBoard }
}
options today { cooks: 1 }
recipe salad {
  ingredients { carrot: 1 pcs }
  let sliced = carrot |> peel |> cut(slice)
}
"""

LOCAL_BAKE = """kitchen home {
  places { oven: Oven }
}
options today { cooks: 1 }
action bakeHot(x: Food, time: Time in 0 s<..) -> x<doneness: done, temp: hot> {
  uses HeatSource<oven, heated: 180 degC>
  takes time @unattended
}
recipe baked {
  ingredients { potato: 1 pcs }
  let cooked = potato |> peel |> bakeHot(20 min)
}
"""

LIQUID = """recipe hotWater {
  ingredients { water: 300 ml }
  let boiled = water |> boilWater
}
menu dinner {
  let cup = make hotWater
  serve cup {
    plate perPerson on FlatPlate { cup }
  }
}
"""

FRY_HIGH = """kitchen home {
  places { stove: IHStove { burners: 2 } }
  tools { pan: FryingPan, knife: Knife, board: CuttingBoard }
}
options today { cooks: 1 }
recipe fried {
  ingredients { potato: 1 pcs }
  let cooked = potato |> peel |> cut(slice) |> fry(5 min, heat: high)
}
"""

FRY_GAS = """kitchen home {
  places { stove: GasStove { burners: 2 } }
  tools { pan: FryingPan, knife: Knife, board: CuttingBoard }
}
options today { cooks: 1 }
recipe fried {
  ingredients { potato: 1 pcs }
  let cooked = potato |> peel |> cut(slice) |> fry(5 min)
}
"""

FRY_IH = """kitchen home {
  places { stove: IHStove { burners: 2 } }
  tools { pan: FryingPan, knife: Knife, board: CuttingBoard }
}
options today { cooks: 1 }
recipe fried {
  ingredients { potato: 1 pcs }
  let cooked = potato |> peel |> cut(slice) |> fry(5 min)
}
"""

LID_COVERED = """kitchen home {
  places { stove: IHStove { burners: 2 } }
  tools { pot: Pot }
}
options today { cooks: 1 }
recipe stew {
  ingredients { water: 500 ml }
  let cooked = simmer(water, 10 min, lid: covered)
}
"""

LID_UNCOVERED = """kitchen home {
  places { stove: IHStove { burners: 2 } }
  tools { pot: Pot }
}
options today { cooks: 1 }
recipe stew {
  ingredients { water: 500 ml }
  let cooked = simmer(water, 10 min, lid: uncovered)
}
"""


def row_of(text, claim_id):
    needle = "| `%s` |" % claim_id
    for line in text.splitlines():
        if line.startswith(needle):
            return line
    return ""


def run(ozen, args, cwd):
    proc = subprocess.run([ozen, *args], cwd=cwd, capture_output=True, text=True)
    return proc.returncode, proc.stdout, proc.stderr


def write(cwd, name, body):
    path = os.path.join(cwd, name)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(body)
    return name


def schedule_body(text):
    lines = []
    for line in text.splitlines():
        if line.startswith("schedule ") or line.startswith("  "):
            lines.append(line)
        elif lines:
            break
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    ap.add_argument("--doc", default="docs/prior-work.md")
    args = ap.parse_args()
    args.ozen = os.path.abspath(args.ozen)
    mismatches = []
    try:
        text = open(args.doc, encoding="utf-8").read()
    except OSError:
        text = ""
    if not text:
        print("prior-work: 0 claims, 1 mismatches")
        return 1

    for claim_id, spec in CLAIMS.items():
        row = row_of(text, claim_id)
        bad = not row
        if row:
            bad = any(phrase not in row for phrase in spec["need"]) or any(phrase in row for phrase in spec["forbid"])
        if bad:
            mismatches.append("%s: row does not state the current meaning" % claim_id)

    with tempfile.TemporaryDirectory() as work:
        holding = write(work, "holding.ozen", HOLDING)
        code, out, err = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", holding], work)
        if code != 0 or out.count("pot#1") < 2:
            mismatches.append("holding: second simmer did not stay on pot#1")
        code, ir, err = run(
            args.ozen, ["check", "--format", "json", "--emit", "ir", "--kitchen", "home", "--options", "today", holding], work
        )
        try:
            nodes = json.loads(ir)["ir"][0]["nodes"]
        except (json.JSONDecodeError, KeyError, IndexError, TypeError):
            nodes = []
        if not any(n.get("continues") for n in nodes):
            mismatches.append("holding: IR has no continues")

        peel = write(work, "peel.ozen", PEEL_CUT)
        code, out, err = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", peel], work)
        if code != 0 or " peel " not in out or " cut " not in out:
            mismatches.append("preparing-time: peel and cut are not separate schedule steps")

        bake = write(work, "bake.ozen", LOCAL_BAKE)
        code, out, err = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", bake], work)
        if code != 0 or "preheat oven#1 to 180 degC" not in out:
            mismatches.append("preparing-time: local heated uses did not insert preheat")

        liquid = write(work, "liquid.ozen", LIQUID)
        code, out, err = run(args.ozen, ["check", "--format", "json", "--entry", "dinner", liquid], work)
        if code == 0 or "TYP014" not in out:
            mismatches.append("put: liquid on FlatPlate is not TYP014")

        high = write(work, "fry-high.ozen", FRY_HIGH)
        code, out, err = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", high], work)
        if code != 0 or "preheat pan#1 to high" not in out:
            mismatches.append("set: fry heat high did not preheat to high")

        covered = write(work, "lid-covered.ozen", LID_COVERED)
        uncovered = write(work, "lid-uncovered.ozen", LID_UNCOVERED)
        _, cov, _ = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", covered], work)
        _, uncov, _ = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", uncovered], work)
        if schedule_body(cov) != schedule_body(uncov):
            mismatches.append("set: covered and uncovered lid schedules differ")

        gas = write(work, "fry-gas.ozen", FRY_GAS)
        ih = write(work, "fry-ih.ozen", FRY_IH)
        _, gas_out, _ = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", gas], work)
        _, ih_out, _ = run(args.ozen, ["debug", "schedule", "--kitchen", "home", "--options", "today", ih], work)
        if schedule_body(gas_out) != schedule_body(ih_out):
            mismatches.append("set: Gas and IH fry schedules differ")

    for line in mismatches:
        print(line, file=sys.stderr)
    print("prior-work: %d claims, %d mismatches" % (len(CLAIMS), len(mismatches)))
    return 1 if mismatches else 0


if __name__ == "__main__":
    sys.exit(main())
