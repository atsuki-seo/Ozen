# Cloud closed loop

A Cloud VM judges its own work from measured evidence. A run with no measurement is not a success. Each start reads the live state again. The start reason is not evidence.

This file is the definition. The work log is [cloud-work.tsv](cloud-work.tsv). The observer is `scripts/cloud-observe.sh`. The lock is `scripts/cloud-lock.sh`. The log gate is `G-REPO-CLOUD-WORK`. The automation prompts are [cloud-automations.md](cloud-automations.md).

## Desired state

- The newest decisive push run of `ci.yml` on `main` succeeded, and `agents.yml` on that commit succeeded.
- No pull request of this repository is open, or the open one is the unit of this run.
- A Cloud VM can run `scripts/setup.sh`, `scripts/goals.sh --lint`, and `scripts/build-plain.sh`, and can read CI for jobs it cannot run.
- Weekly CI is not stale. A later successful `workflow_dispatch` closes a failed weekly `schedule`. Weekly CI runs Monday 12:00 Asia/Tokyo.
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

Measured with a fake `gh` on 2026-12-28:

- A newest push that is still running is unknown and exit 1.
- A newest schedule or in-scope dispatch that is still running is unknown and exit 1.
- `schedule` and `workflow_dispatch` are one class. The newest completed run of either class is decisive. A failed weekly schedule followed by a successful dispatch is green.
- A later failed dispatch after a successful schedule is red.
- A cancelled push is skipped. The previous completed push is decisive.
- A dispatch whose title has `fail_job=` other than `fail_job=none` is out of scope.
- `gh run list` failure is unknown and exit 1, unless `OZEN_CI_UNKNOWN_OK=1`.
- The newest push run of `agents.yml` on `main` is read as well. A newest agents run that is still running is unknown. A failed or cancelled agents run is red, even when `ci.yml` is green. On 2026-12-27 agents run `52033762163` failed on `e797084a` while `ci.yml` was green, and `--main` then printed `main is green` and exit 0.

`scripts/check-schedule-age.sh` (`G-REPO-SCHEDULE-AGE`) treats a successful schedule or dispatch as the weekly success. On 2026-12-26 it printed `schedule: 11 runs read, the newest success 0 days old` while weekly run `50782312320` was still a failure.

The daily procedure still reads the raw lists through `scripts/cloud-observe.sh`.

## Actuator

One run does one unit, or none.

1. If the push or agents run is red, or the newer of the newest completed schedule and the newest completed dispatch failed, repair only. A later successful dispatch closes a failed weekly schedule.
2. If this repository has an open pull request, review its diff, close its CI and review comments, and land it on `main` when those checks are green. One pull request is either a move that does not change outputs, or a behavior fix, not both.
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

A start that never ran, a start that did nothing, a failed start, and a successful start must be distinguishable. Silence is not success. `scripts/cloud-notify.sh` posts one line to Discord. The webhook URL is `OZEN_DISCORD_WEBHOOK`, or `~/.config/ozen/discord-webhook` on the owner's machine. The URL is not in this repository.

## Automations

Three automations follow [cloud-automations.md](cloud-automations.md):

1. Repair. GitHub CI completion. `Workflow run completed` matches only a `push` run. Schedule and dispatch do not match it. `CI completed` can fire once per check. The repair prompt re-reads every list and takes the lock.
2. Daily unit. 09:00 Asia/Tokyo.
3. Pull request. Pull request events and review comments. The run reviews the diff, fixes CI and review findings, and lands the pull request on `main` when CI is green and no review comment remains open.

Each run notifies Discord through `scripts/cloud-notify.sh`.

## Preferences

Set on 2026-12-26:

- Daily time and time zone: 09:00 Asia/Tokyo.
- Notify target: Discord. The webhook URL stays out of this repository. Do not send to a personal email.
- A later successful dispatch closes a failed weekly schedule.
- Automations run as Me. This is a personal account.

To change one, say the new value in chat. The next run writes it here.
