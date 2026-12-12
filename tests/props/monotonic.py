# SPDX-License-Identifier: MIT OR Apache-2.0
import argparse
import os
import re
import subprocess
import sys
import tempfile

OPTIONS = """
options propsOptions {
  cooks: 1
}
"""

PEOPLE = """
options propsPeople {
  cooks: 1
  servings: %d
  diners: [%s]
}
"""

KITCHEN = """
kitchen propsKitchen {
  places {
    stove: IHStove { burners: 3 }
    oven: Oven
    microwave: Microwave
    toaster: Toaster
    fridge: Fridge
    freezer: Freezer
  }
  tools {
    board: CuttingBoard
    knife: Knife
    peeler: Peeler
    pan: FryingPan
    pot: Pot
    bowl: MixingBowl
    colander: Colander
    chopsticks: CookingChopsticks
    ladle: Ladle
    whisk: Whisk
    spoon: MeasuringSpoon
    cooker: RiceCooker
    blender: Blender
  }
  tableware {
    deep: DeepPlate { count: 8 }
    flat: FlatPlate { count: 8 }
    soup: SoupBowl { count: 8 }
    rice: RiceBowl { count: 8 }
    glass: Glass { count: 8 }
  }
}
"""

LINE = re.compile(r"^(error|warning|info) (\S+) (\S+) (\S+?)(?: args=(\[.*?\]))?(?: via \S+(?:, \S+)*)?: ")
TIME_CODES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "scripts", "time-codes.txt")
# A time code (the critical path, a serve or use within a time) is a result of the times of a schedule, which a
# kitchen or options may shorten or lengthen, so it is not a diagnostic that more information must keep.
EXEMPT = ("ASM", "TYP020", "TYP030") + tuple(
    l.split("#")[0].strip() for l in open(TIME_CODES, encoding="utf-8") if l.split("#")[0].strip())
DISH = re.compile(r"^(recipe|menu) \w+(?:\(([^)]*)\))?", re.M)
STATED = r"\b%s: (?:Count (?:in \d+\.\.\d+ )?= )?(\d+)\b(?!\.\.)"


def diagnostics(ozen, path, extra):
    out = subprocess.run([ozen, "check", *extra, os.path.basename(path)], cwd=os.path.dirname(path),
                         capture_output=True, text=True).stdout
    found = set()
    for line in out.splitlines():
        m = LINE.match(line)
        # An info of the schedule describes the plan it chose (a variant, an inserted wash), which more
        # information may change.
        if m and not m.group(2).startswith(EXEMPT) and not (m.group(1) == "info" and m.group(2).startswith("SCH")):
            found.add((m.group(2), m.group(3), m.group(4), m.group(5) or ""))
    return found


# The people of the options change the amounts and the number of plates of a dish, and each diagnostic that
# names one of them. So they are added only when one number leaves every dish of the file as it is: the number
# each dish states, and 1 for a dish that states none.
def people_of(text):
    counts = set()
    for kind, params in DISH.findall(text):
        name = "people" if kind == "menu" else "servings"
        stated = re.search(STATED % name, params)
        if stated:
            counts.add(int(stated.group(1)))
        elif kind == "menu" or not re.search(r"\bservings:", params):
            counts.add(1)
    if len(counts) > 1:
        return None
    count = counts.pop() if counts else 2
    return count if 1 <= count <= 8 else None


def candidates(root):
    for d, _, files in os.walk(os.path.join(root, "tests", "golden")):
        for f in sorted(files):
            if not f.endswith(".ozen"):
                continue
            path = os.path.join(d, f)
            if not os.path.exists(path[:-5] + ".out"):
                continue
            try:
                text = open(path, encoding="utf-8").read()
            except UnicodeDecodeError:
                continue
            first = text.splitlines()[0] if text else ""
            if first.startswith("// args:") and first.split()[2:3] != ["check"]:
                continue
            if first.startswith("// args:") and len(first.split()) > 3:
                continue
            if "recipe" not in text and "menu" not in text:
                continue
            yield path, text


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ozen", required=True)
    a = ap.parse_args()
    ozen = os.path.abspath(a.ozen)
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    cases = peopled = decreases = 0
    none, options, kitchen = (), ("--options", "propsOptions"), ("--kitchen", "propsKitchen")
    with tempfile.TemporaryDirectory() as tmp:
        for path, text in sorted(candidates(root)):
            work = os.path.join(tmp, os.path.basename(path))
            count = people_of(text)
            steps = [(none, options), (none, kitchen), (options, options + kitchen), (kitchen, options + kitchen)]
            added = ""
            if count is not None:
                people = ("--options", "propsPeople")
                steps += [(none, people), (people, people + kitchen), (kitchen, people + kitchen)]
                added = PEOPLE % (count, ", ".join(["Diner {}"] * count))
                peopled += 1
            with open(work, "w", encoding="utf-8") as f:
                f.write(text + OPTIONS + added + KITCHEN)
            found = {flags: diagnostics(ozen, work, flags) for step in steps for flags in step}
            cases += 1
            for lower, higher in steps:
                missing = found[lower] - found[higher]
                if missing:
                    decreases += 1
                    print(f"decrease: {os.path.relpath(path, root)}: {' '.join(lower) or 'no flag'} -> "
                          f"{' '.join(higher)}: {sorted(missing)}", file=sys.stderr)
    print(f"monotonic: {cases} cases, {decreases} decreases")
    return 0 if decreases == 0 and peopled > 0 else 1


sys.exit(main())
