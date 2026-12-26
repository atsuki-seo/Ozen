# Cloud automation prompts

Each automation reads [cloud-loop.md](cloud-loop.md) and this file. The start reason is not evidence. Read the live lists on every start.

A start that cannot notify Discord is a failed start. Call `scripts/cloud-notify.sh` before exit, including when the unit is to do nothing.

## Shared start

1. Read `docs/cloud-loop.md`.
2. Run `scripts/cloud-observe.sh`. If it exits unknown, run `scripts/cloud-notify.sh failed` with the unknown line and stop.
3. Run `scripts/cloud-lock.sh acquire` with this run id. If the lock is held, run `scripts/cloud-notify.sh did-nothing` with the holder and stop.
4. Do only the unit named below.
5. Append one row to `docs/cloud-work.tsv`. Keep the webhook URL out of the repository.
6. Run `scripts/cloud-lock.sh release` with this run id.
7. Run `scripts/cloud-notify.sh` with `succeeded`, `did-nothing`, or `failed`.

## Repair

Do this unit only.

If `main` is green, notify `did-nothing` and stop. If `main` is red, repair only the failing push, agents, schedule, or dispatch run. Do not open a new unit of gate work, refactor, or language change. Do not review or land a pull request.

## Daily unit

Do this unit only.

If `main` is red, repair only. If a pull request of this repository is open, do the pull request unit. Otherwise do one of these, or none: strengthen a weak gate, or move code without changing outputs. Do not change the language in this run.

## Pull request

Do this unit only.

If `main` is red, notify `did-nothing` and stop. Repair belongs to the repair automation.

If no pull request of this repository is open, notify `did-nothing` and stop.

Review the diff of the open pull request. Check the layer, unlisted output changes, missing gates, weakened gates, golden drift, personal email, and personal paths. Fix CI failures and review comments on that pull request. One pull request is either a move that does not change outputs, or a behavior fix, not both.

When CI is green and no review comment remains open, land the pull request on `main` with the noreply author. Do not force-push. Do not change branch protection.
