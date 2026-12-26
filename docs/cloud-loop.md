# Cloud closed loop

A Cloud VM judges its own work from measured evidence. A run with no measurement is not a success. Each start reads the live state again. The start reason is not evidence.

This file is the definition. The work log is [cloud-work.tsv](cloud-work.tsv). The observer is `scripts/cloud-observe.sh`. The lock is `scripts/cloud-lock.sh`. The log gate is `G-REPO-CLOUD-WORK`.

## Desired state

- The newest decisive push run of `ci.yml` on `main` succeeded, and `agents.yml` on that commit succeeded.
- No pull request of this repository is open, or the open one is the unit of this run.
- A Cloud VM can run `scripts/setup.sh`, `scripts/goals.sh --lint`, and `scripts/build-plain.sh`, and can read CI for jobs it cannot run.
- Weekly CI is not stale. Whether a later successful `workflow_dispatch` closes a failed weekly `schedule` is unset. See Preferences.
- Tool versions on the VM match `toolchain.txt` where the desired state names a pin: clang 17.0.0 from Swift 6.2.3, CMake, Node.js, and the Python packages. gcc may differ on a development machine; `scripts/setup.sh` reports that.

## Observed state

Read these on every start. A previous note is not an observation.

- `gh run list` for `ci.yml` push, `ci.yml` schedule, `ci.yml` workflow_dispatch, and `agents.yml` push, on `main`.
- Open pull requests, merge settings, branch protection, and rulesets.
- The current `ozen` binary and one recipe check.
- Cloud environments, Builds, the active Build id, and the commit that Build recorded.
- Tool versions on the machine that is judging.

`scripts/cloud-observe.sh` reads the GitHub lists. It does not trust `scripts/check-ci-green.sh` alone.

## Oracle

Each input is green, red, unknown, or out of scope.

| Input | Green | Red | Unknown | Out of scope |
| --- | --- | --- | --- | --- |
| `ci.yml` push on `main` | newest completed, not cancelled, conclusion success | newest completed, not cancelled, other conclusion | `gh` failed, no completed push, or newest push still running | none |
| `ci.yml` schedule on `main` | newest completed schedule succeeded | newest completed schedule failed or cancelled | `gh` failed, or newest schedule still running | none |
| `ci.yml` dispatch on `main` | newest completed dispatch with `fail_job=none` succeeded | that dispatch failed or cancelled | `gh` failed, or newest dispatch still running | a dispatch whose title has `fail_job=` other than `fail_job=none` |
| `agents.yml` push on `main` | newest completed run succeeded | newest completed run failed | `gh` failed, no run, or newest still running | none |
| Open pull requests of this repository | none open | one or more open, when this run is not already on that pull request | `gh` failed | none |
| Cloud Build | active Build succeeded and recorded a commit | last Build failed | API or dashboard unreadable, or no environment | none |
| VM tools | pins of this file match | a required pin differs | a tool is missing | iOS, wasm, Chrome, Emscripten, Android, fuzz: read CI |
| Current `ozen` | `ozen --version` and one recipe check ran | the binary is missing or the check cannot run | the build did not finish | none |

Unknown stops the run. Unknown is not green and not "did nothing".

Jobs the Linux VM runs: `scripts/setup.sh`, `scripts/goals.sh --lint`, and `scripts/build-plain.sh`. `--push-local` sets `OZEN_PUSH_RANGE=origin/main..HEAD`. On a clone whose `HEAD` is `origin/main` that range is empty, and `G-REPO-PUBLIC` fails because it examined nothing. The install skips `--push-local` in that case and reads CI for the push-class jobs. Jobs the VM does not run: wasm, ios, android, fuzz. Those stay on CI until a measurement shows the VM can run them.

### What `scripts/check-ci-green.sh` does today

Measured with a fake `gh` on 2026-12-26:

- A newest push that is still running is skipped. The checker then reads the previous completed push and can exit 0.
- A newest schedule that is still running is skipped. The checker then reads an older dispatch.
- `schedule` and `workflow_dispatch` are one class. The newest completed run of either class is decisive. A failed weekly schedule followed by a successful dispatch is green.
- A later failed dispatch after a successful schedule is red.
- A cancelled push is skipped. The previous completed push is decisive.
- `gh run list` failure is unknown and exit 1, unless `OZEN_CI_UNKNOWN_OK=1`.

`scripts/check-schedule-age.sh` (`G-REPO-SCHEDULE-AGE`) treats a successful schedule or dispatch as the weekly success. On 2026-12-26 it printed `schedule: 11 runs read, the newest success 0 days old` while weekly run `50782312320` was still a failure.

The daily procedure therefore reads the raw lists through `scripts/cloud-observe.sh`. Repair of `check-ci-green.sh` waits until the Cloud Build, this definition, and the work log exist.

## Actuator

One run does one unit, or none.

1. If the push or agents run is red, or the newer of the newest completed schedule and the newest completed dispatch failed, repair only. A failed weekly schedule followed by a later successful dispatch is reported. Whether that dispatch closes the weekly failure stays a preference.
2. If this repository has an open pull request, close its CI and review comments.
3. Strengthen a gate or CI check that missed a failure, or that is weak, duplicate, or a false positive.
4. Move code without changing outputs.
5. Change the language only when the layer is known and a plan plus goldens can judge it.

Doing nothing is a valid unit. Language work does not start in a run that also proposes a scope change.

Do not start units 3 to 5 until a Cloud Build has succeeded and this definition and the work log are on `main`.

## Work log

`docs/cloud-work.tsv` is the record the next clone reads. Columns:

`ts	facts	unit	skipped	ci_run	build_id	notify`

Each cell is one line. Use `-` when a field has no value. Do not write a personal email or a personal path.

`G-REPO-CLOUD-WORK` fails on an empty file, a missing column, a short row, or a cell that is empty. The self-test plants those faults, passes an empty input as a failure, and passes the tracked file.

## Lock

Repair, the daily unit, and pull-request work share one writer. `scripts/cloud-lock.sh acquire RUN_ID` takes `refs/heads/cloud-loop-lock` by a fast-forward push. A second live holder exits 1. A holder older than two hours is stale. `release RUN_ID` drops the lock only when that run still holds it. Instructions in a prompt are not the lock.

## Heartbeat

A start that never ran, a start that did nothing, a failed start, and a successful start must be distinguishable at the notify target. Silence is not success. The notify target is unset. See Preferences.

## Automations

Three automations, left disabled until the enable conditions hold:

1. Repair. GitHub CI completion. `Workflow run completed` matches only a `push` run. Schedule and dispatch do not match it. `CI completed` can fire once per check. The repair prompt re-reads every list and takes the lock.
2. Daily unit. Time and time zone stay unset. A candidate is 09:00 Asia/Tokyo. That candidate is a preference.
3. Pull request. Pull request events and review comments.

Enable only when all of these are true:

- A Cloud Build succeeded.
- The environment reads this repository's `.cursor/environment.json`.
- The three prompts do not take each other's unit.
- A failed run and a run that did nothing both notify the chosen target.
- Repair and the daily unit cannot both change code for the same failure.
- The preferences below are set.

## Preferences

These stay unset until the owner names them:

- Daily time and time zone.
- Which notify target to use when more than one works.
- Whether a later successful dispatch closes a failed weekly schedule.
- Whether an automation runs as Me or as a service account.

To set one, say the value in chat. The next run writes it here and only then enables the matching automation.
