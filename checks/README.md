# checks/

Host-side checks, run with [uv](https://docs.astral.sh/uv/) from the repository root.

## The timing budget (design D17)

```
uv run checks/timing.py          # print every path's margin; exit 1 on a failing or unverified path
uv run pytest checks/            # the script's own tests
```

**Files:**
- `timing.py` computes each path's margin.
- `timing-figures.toml` holds:
  - **Figures:** one value each, with its source tag.
  - **Derived quantities:** arithmetic on the figures.
  - **Paths:** each compares a `have` expression with a `need` expression. Its `kind` is `at_least` or `at_most`.

**How a run fails.** `[global]` lists two kinds of reserve to take from margins:
- **`subtract_from_every_margin`:** currently the clock distributor's skew. A path worked from the parts' absolute limits, with no distributor output in it, sets `skew_reserve = false` to skip that charge.
- **`subtract_when_using`:** a name mapped to terms. They are taken from every path that uses that name, directly or through derived quantities, even one with `skew_reserve = false`. Currently `rise` maps to `phi2_duty_err`, so every path that places PHI2's rise is charged for PHI2's duty-cycle error.

The run fails when:
- any margin is negative, unless the path is marked pending, or
- a path uses a figure that isn't verified, unless the figure is marked pending.

**Pending.** Some figures can only be measured on a board, in a later change. Such a figure keeps its `[inference]` tag and adds `pending = "<change>"`, naming that change. A path that uses it, and no other unverified figure, is reported PENDING. A path may carry `pending` too, which lets it show a negative margin as PENDING instead of FAIL. Two rules stop pending from hiding anything:
- A pending path must use at least one pending figure.
- A verified figure can't be pending. When the measurement arrives, change the tag to `[measured: ...]` and remove `pending`.

Currently five figures and two paths await `board-bring-up`. Each run lists them at its end.

**What counts as verified.** A figure is verified when each part of its tag is one of:
- a citation `[KEY p. N]` whose key is defined in `parts/sources.md` or the guide's `sources.md`
- `[decided: ...]`
- `[measured: ...]`

`[inference]`, a missing tag or an unknown key is unverified.

**Conventions.** Times are in nanoseconds, from the PHI2 fall that starts an access. Each figure is worst case for the path that uses it.

**Adding a path.** Add a `[[path]]` table to the figures file. Any new figure needs its source tag, and the run should show the new path's margin.
