# CI diagnosis and recovery — render refactor PR #2 (2026-11-20)

## What the GitHub API proves

The newest GitHub Actions job is **not reaching a runner**:

- Workflow run: https://github.com/kuifye/pvzHE_psv/actions/runs/44682119360
- Job conclusion: `failure`
- `runner_id=0`, `runner_name=""`, `steps=[]`
- Started and completed in roughly two seconds.

An earlier host-regression job did start correctly:

- Workflow run: https://github.com/kuifye/pvzHE_psv/actions/runs/42147255811
- `runner_id=1000000033`
- Steps include checkout, Python, sanitizer tests and completion.
- Conclusion: `success` (2026-11-06).

All 35 earlier runs of the initial render-guard workflow on this branch
reported failure before executable steps. Both the prior workflow and the
updated one have this pattern. **Therefore these failures are not evidence
that `tools/check_render_phase.py` or the C tests ran and failed.**

The exact account/platform reason cannot be read from the available
repository-scoped GitHub API. Possible causes include Actions billing/quota
or budget settings for this private repository, an account billing lock,
repository Actions policy, or an infrastructure/runner allocation issue.
Do **not** guess which cause is confirmed from `runner_id=0` alone.

## Code-side CI repairs already made

The workflow `.github/workflows/psv-render-guard.yml` now:

1. Runs **once per PR**, rather than twice from push plus PR.
2. Includes renderer and zombie sprite submission source changes in path
   filters, rather than only changes to `battle_render*`.
3. Runs the source invariant guard (`python tools/check_render_phase.py`).
4. Compiles and executes the quad contract test using
   `sh tools/host_probe/check_render_quad.sh`.
5. Supports manual `workflow_dispatch` and cancels obsolete runs.

The quad contract uses the repository's actual
`native/src/rendering/sprite_quad.c` and the real
`native/src/animation/sprite_draw_stats.h` with a Vita2D host mock and
`PVZ_PERF_STATS=0`. It verifies normal draw forwarding, mirrored UV and
geometry, failure fallback and invalid input behavior.

That host compilation command was exercised in an isolated local C fixture
with `cc -std=c11 -O2 -Wall -Wextra -Werror -DPVZ_PERF_STATS=0`.
The quad probe **passed** there; this does not establish a full-source
VitaSDK build.

## Actions needed to unblock GitHub-hosted CI

An account owner should inspect the **Actions run details** in the web UI
for any failed-to-start job annotation or repository-level warning.
If GitHub says usage or billing is blocked, check account
**Settings → Billing and licensing** (Actions compute usage, budgets and
payment status). Also inspect repository **Settings → Actions → General**
for blocked runners or workflow policies. The available GitHub connector
cannot read or modify account billing controls.

If those controls look correct, check GitHub Status and contact GitHub
Support with run 44682119360 and the `runner_id=0 / steps=[]` evidence.

Once the upstream issue is resolved, rerun the latest failed workflow.
Success requires both **Verify render-phase source invariants** and
**Compile and run quad submission contract** to execute on an actual runner
and return `success`. Keep PR #2 in draft until then, plus a separate
full VitaSDK compile and subsequent PSV device visual/performance validation.

## Local/host fallback

From repository root (Linux with Python 3 and a C compiler):

```sh
python3 tools/check_render_phase.py
sh tools/host_probe/check_render_quad.sh
```

These are checks against architectural regressions, **not** substitutes
for PSV VPK compilation or the real 100/200/300-zombie performance runs.
