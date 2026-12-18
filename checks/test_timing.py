"""Tests for the timing-budget check. Run with `uv run pytest checks/`."""

import io
import textwrap

import pytest

import timing

SOURCES = """\
# Sources

#### WDC-816
- the CPU

| TI-UART | the UART | file |
"""


def write(tmp_path, figures_toml):
    sources = tmp_path / "sources.md"
    sources.write_text(SOURCES)
    figures = tmp_path / "figures.toml"
    figures.write_text(textwrap.dedent(figures_toml))
    return figures, [sources]


def check(tmp_path, figures_toml):
    return check_with(tmp_path, figures_toml)


def check_with(tmp_path, figures_toml, osc_mhz=None, sets=()):
    figures, indexes = write(tmp_path, figures_toml)
    out = io.StringIO()
    status = timing.run(figures, indexes, out=out, osc_mhz=osc_mhz, sets=sets)
    return status, out.getvalue()


GOOD = """\
    [figures]
    period = { value = 125, source = "[decided: owner]" }
    t_dsr = { value = 10, source = "[WDC-816 p. 27]" }
    t_rd = { value = 60, source = "[TI-UART p. 7]" }
    skew = { value = 1, source = "[measured: rev 0, 2026-12-17]" }

    [derived]
    deadline = "2 * period - t_dsr"

    [global]
    subtract_from_every_margin = ["skew"]

    [[path]]
    name = "UART read"
    kind = "at_most"
    have = "62.5 + t_rd"
    need = "deadline"

    [[path]]
    name = "strobe width"
    kind = "at_least"
    have = "period"
    need = "80"
"""


def test_passing_paths_exit_zero_with_margins(tmp_path):
    status, out = check(tmp_path, GOOD)
    assert status == 0, out
    figures, derived, paths, terms = timing.load(*write(tmp_path, GOOD))
    results = timing.evaluate(figures, derived, paths, terms)
    assert [r.margin for r in results] == [240 - 122.5 - 1, 125 - 80 - 1]
    assert all(r.status == "ok" for r in results)


def test_negative_margin_fails_the_run(tmp_path):
    status, out = check(tmp_path, GOOD.replace('need = "80"', 'need = "130"'))
    assert status == 1
    assert "FAIL" in out


def test_untagged_figure_fails_the_run(tmp_path):
    status, out = check(tmp_path, GOOD.replace('t_rd = { value = 60, source = "[TI-UART p. 7]" }', "t_rd = { value = 60 }"))
    assert status == 1
    assert "UNVERIFIED" in out and "no source tag" in out


def test_inference_figure_fails_the_run(tmp_path):
    status, out = check(tmp_path, GOOD.replace("[TI-UART p. 7]", "[inference]"))
    assert status == 1
    assert "tagged [inference]" in out


def test_inference_anywhere_in_a_tag_fails(tmp_path):
    status, _ = check(tmp_path, GOOD.replace("[TI-UART p. 7]", "[TI-UART p. 7; inference]"))
    assert status == 1


def test_unknown_source_key_fails_the_run(tmp_path):
    status, out = check(tmp_path, GOOD.replace("[TI-UART p. 7]", "[XX-NOPE p. 7]"))
    assert status == 1
    assert "unknown source key XX-NOPE" in out


def test_unverified_figure_reaches_paths_through_derived_quantities(tmp_path):
    figures, indexes = write(tmp_path, GOOD.replace("[WDC-816 p. 27]", "[inference]"))
    results = timing.evaluate(*timing.load(figures, indexes))
    assert results[0].unverified == ["t_dsr"]
    assert results[1].unverified == []


def test_unverified_global_term_reaches_every_path(tmp_path):
    figures, indexes = write(tmp_path, GOOD.replace("[measured: rev 0, 2026-12-17]", "[inference]"))
    results = timing.evaluate(*timing.load(figures, indexes))
    assert all(r.unverified == ["skew"] for r in results)


def test_a_path_can_opt_out_of_the_skew_reserve(tmp_path):
    text = GOOD.replace('need = "80"', 'need = "80"\n    skew_reserve = false')
    text = text.replace("[measured: rev 0, 2026-12-17]", "[inference]")
    results = {r.name: r for r in timing.evaluate(*timing.load(*write(tmp_path, text)))}
    assert results["strobe width"].margin == pytest.approx(125 - 80)
    assert results["strobe width"].unverified == []
    assert results["UART read"].margin == pytest.approx(240 - 122.5 - 1)
    assert results["UART read"].unverified == ["skew"]


WHEN_USING = """\
    [global.subtract_when_using]
    deadline = ["duty"]
"""


def with_duty(text, duty_source="[inference]"):
    text = text.replace(
        'skew = { value = 1, source = "[measured: rev 0, 2026-12-17]" }',
        'skew = { value = 1, source = "[measured: rev 0, 2026-12-17]" }\n'
        f'    duty = {{ value = 2, source = "{duty_source}" }}',
    )
    return text.replace('subtract_from_every_margin = ["skew"]\n', 'subtract_from_every_margin = ["skew"]\n\n' + WHEN_USING)


def test_when_using_reserve_reaches_only_paths_that_use_the_name(tmp_path):
    results = {r.name: r for r in timing.evaluate(*timing.load(*write(tmp_path, with_duty(GOOD))))}
    assert results["UART read"].margin == pytest.approx(240 - 122.5 - 1 - 2)
    assert results["UART read"].unverified == ["duty"]
    assert results["strobe width"].margin == pytest.approx(125 - 80 - 1)
    assert results["strobe width"].unverified == []


def test_when_using_reserve_ignores_the_skew_opt_out(tmp_path):
    text = with_duty(GOOD).replace('need = "deadline"', 'need = "deadline"\n    skew_reserve = false')
    results = {r.name: r for r in timing.evaluate(*timing.load(*write(tmp_path, text)))}
    assert results["UART read"].margin == pytest.approx(240 - 122.5 - 2)
    assert results["UART read"].unverified == ["duty"]


def test_when_using_reserve_with_an_unknown_name_is_a_file_error(tmp_path):
    status, out = check(tmp_path, with_duty(GOOD).replace("deadline = [", "nowhere = ["))
    assert status == 2
    assert "unknown name 'nowhere'" in out


def test_when_using_must_map_names_to_lists(tmp_path):
    status, out = check(tmp_path, with_duty(GOOD).replace('deadline = ["duty"]', 'deadline = "duty"'))
    assert status == 2
    assert "subtract_when_using" in out


PENDING_SKEW = 'skew = { value = 1, source = "[inference]", pending = "board-bring-up" }'
MEASURED_SKEW = 'skew = { value = 1, source = "[measured: rev 0, 2026-12-17]" }'


def test_a_pending_figure_makes_paths_pending_and_the_run_pass(tmp_path):
    figures, indexes = write(tmp_path, GOOD.replace(MEASURED_SKEW, PENDING_SKEW))
    results = timing.evaluate(*timing.load(figures, indexes))
    assert all(r.status == "PENDING" for r in results)
    assert all(r.unverified == [] and r.pending_figures == ["skew"] for r in results)
    status, out = check(tmp_path, GOOD.replace(MEASURED_SKEW, PENDING_SKEW))
    assert status == 0, out
    assert "skew = 1: board-bring-up" in out
    assert "0 failing, 0 unverified, 2 pending" in out


def test_a_negative_margin_still_fails_on_a_pending_figure_alone(tmp_path):
    text = GOOD.replace(MEASURED_SKEW, PENDING_SKEW).replace('need = "80"', 'need = "200"')
    status, out = check(tmp_path, text)
    assert status == 1
    assert "FAIL" in out


def test_a_pending_path_may_have_a_negative_margin(tmp_path):
    text = GOOD.replace(MEASURED_SKEW, PENDING_SKEW).replace(
        'need = "80"', 'need = "200"\n    pending = "board-bring-up"'
    )
    results = {r.name: r for r in timing.evaluate(*timing.load(*write(tmp_path, text)))}
    assert results["strobe width"].margin < 0
    assert results["strobe width"].status == "PENDING"
    status, out = check(tmp_path, text)
    assert status == 0, out
    assert "strobe width: -76.0 ns, awaiting board-bring-up" in out


def test_a_pending_path_with_another_unverified_figure_is_unverified(tmp_path):
    text = GOOD.replace(MEASURED_SKEW, PENDING_SKEW).replace("[WDC-816 p. 27]", "[inference]")
    text = text.replace('need = "deadline"', 'need = "deadline"\n    pending = "board-bring-up"')
    results = {r.name: r for r in timing.evaluate(*timing.load(*write(tmp_path, text)))}
    assert results["UART read"].status == "UNVERIFIED"
    assert results["UART read"].unverified == ["t_dsr"]


def test_a_pending_path_must_use_a_pending_figure(tmp_path):
    text = GOOD.replace('need = "80"', 'need = "80"\n    pending = "board-bring-up"')
    status, out = check(tmp_path, text)
    assert status == 2
    assert "uses no pending figure" in out


def test_a_verified_figure_cannot_be_pending(tmp_path):
    text = GOOD.replace(MEASURED_SKEW, MEASURED_SKEW[:-2] + ', pending = "board-bring-up" }')
    status, out = check(tmp_path, text)
    assert status == 2
    assert "can't be pending" in out


def test_unused_unverified_figure_does_not_fail(tmp_path):
    skew = 'skew = { value = 1, source = "[measured: rev 0, 2026-12-17]" }'
    status, out = check(tmp_path, GOOD.replace(skew, skew + '\n    spare = { value = 3, source = "[inference]" }'))
    assert status == 0, out


def test_unknown_name_is_a_file_error(tmp_path):
    status, out = check(tmp_path, GOOD.replace('have = "period"', 'have = "perido"'))
    assert status == 2
    assert "unknown name 'perido'" in out


def test_only_arithmetic_is_evaluated(tmp_path):
    status, out = check(tmp_path, GOOD.replace('have = "period"', "have = \"__import__('os').getcwd()\""))
    assert status == 2
    assert "unsupported expression" in out


def test_derived_cycle_is_a_file_error(tmp_path):
    status, out = check(tmp_path, GOOD.replace('deadline = "2 * period - t_dsr"', 'deadline = "deadline + 1"'))
    assert status == 2
    assert "depends on itself" in out


def test_functions_min_max_ln(tmp_path):
    toml = GOOD.replace('have = "period"', 'have = "max(period, 100) + min(1, 2) + ln(1)"')
    figures, indexes = write(tmp_path, toml)
    results = timing.evaluate(*timing.load(figures, indexes))
    assert results[1].have == pytest.approx(126)


@pytest.mark.parametrize(
    "tag, problem",
    [
        ("[WDC-816 p. 27]", None),
        ("[WDC-816 pp. 36–42]", None),
        ("[decided: design]", None),
        ("[WDC-816 p. 27; decided: design]", None),
        ("", "no source tag"),
        ("WDC-816 p. 27", "no source tag"),
        ("[inference]", "tagged [inference]"),
        ("[WDC-816]", "unrecognized source 'WDC-816'"),
        ("[guess]", "unrecognized source 'guess'"),
    ],
)
def test_check_source(tag, problem):
    assert timing.check_source(tag, {"WDC-816"}) == problem


def test_real_figures_file_loads_and_every_path_evaluates():
    figures, derived, paths, terms = timing.load(timing.DEFAULT_FIGURES)
    results = timing.evaluate(figures, derived, paths, terms)
    assert results, "the figures file defines no paths"
    names = [r.name for r in results]
    assert len(names) == len(set(names)), "two paths share a name"


# ---------------------------------------------------------------- --osc, --set and the clock trend (design D6)

CLOCKED = """\
    [figures]
    phi2_period = { value = 125, source = "[decided: owner]" }
    osc_period = { value = 31.25, source = "[decided: design]" }
    t_dsr = { value = 10, source = "[WDC-816 p. 27]" }
    t_h = { value = 10, source = "[WDC-816 p. 27]" }

    [[path]]
    name = "setup"
    kind = "at_most"
    have = "phi2_period / 2 + osc_period"
    need = "phi2_period - t_dsr"

    [[path]]
    name = "hold"
    kind = "at_least"
    have = "t_h + 1"
    need = "t_h"
"""

FREQUENCIES_MHZ = (32, 30, 28, 24, 20, 16)  # the system-bus spec's "timing budget at slower clocks"


def margins_at(mhz, figures, derived, paths, reserve):
    results = timing.evaluate(timing.override(figures, mhz), derived, paths, reserve)
    return {r.name: r for r in results}


def test_osc_sets_both_clock_periods(tmp_path):
    figures, indexes = write(tmp_path, CLOCKED)
    loaded, *_ = timing.load(figures, indexes)
    changed = timing.override(loaded, osc_mhz=16)
    assert changed["osc_period"].value == pytest.approx(62.5)
    assert changed["phi2_period"].value == pytest.approx(250)
    assert loaded["osc_period"].value == 31.25, "override must not change the loaded figures"


def test_osc_needs_both_clock_figures(tmp_path):
    status, out = check_with(tmp_path, GOOD, osc_mhz=16)
    assert status == 2
    assert "--osc needs" in out


def test_osc_must_be_positive(tmp_path):
    status, out = check_with(tmp_path, CLOCKED, osc_mhz=0)
    assert status == 2


def test_set_overrides_one_figure(tmp_path):
    status, out = check_with(tmp_path, GOOD, sets=[("t_rd", 70)])
    assert status == 0, out
    assert "--set t_rd = 70" in out
    assert "240.0 >= 132.5" not in out and "<= 240.0" in out


def test_set_rejects_a_name_that_isnt_a_figure(tmp_path):
    status, out = check_with(tmp_path, GOOD, sets=[("nowhere", 1)])
    assert status == 2
    assert "not a figure" in out


def test_set_rejects_a_derived_quantity(tmp_path):
    status, out = check_with(tmp_path, GOOD, sets=[("deadline", 1)])
    assert status == 2
    assert "not a figure" in out


def test_each_line_says_whether_its_margin_grows_or_is_fixed(tmp_path):
    status, out = check_with(tmp_path, CLOCKED)
    assert status == 0, out
    assert any("grows" in line and "setup" in line for line in out.splitlines())
    assert any("fixed" in line and "hold" in line for line in out.splitlines())
    assert "1 fixed in time; 0 shrinking" in out


def test_a_shrinking_margin_is_flagged(tmp_path):
    status, out = check_with(tmp_path, CLOCKED.replace('need = "t_h"', 'need = "t_h + osc_period / 100"'))
    assert any("SHRINKS" in line and "hold" in line for line in out.splitlines())


def test_main_parses_osc_and_set(tmp_path, capsys):
    figures, _ = write(tmp_path, CLOCKED)
    status = timing.main(["timing.py", str(figures), "--osc", "16", "--set", "t_h=12", "--set", "t_dsr=5"])
    out = capsys.readouterr().out
    # The fixture's citations resolve only against the test's own sources.md, so the real indexes
    # call them unknown: what matters here is that the options reached the run.
    assert "--set t_h = 12" in out and "--set t_dsr = 5" in out
    assert "phi2_period = 250.00 ns" in out
    assert status in (0, 1)


def test_main_rejects_a_malformed_set(capsys):
    assert timing.main(["timing.py", "--set", "t_h"]) == 2


def test_real_budget_no_margin_shrinks_as_the_clock_slows():
    figures, derived, paths, reserve = timing.load(timing.DEFAULT_FIGURES)
    runs = [margins_at(mhz, figures, derived, paths, reserve) for mhz in FREQUENCIES_MHZ]
    for faster, slower, mhz in zip(runs, runs[1:], FREQUENCIES_MHZ[1:]):
        for name, result in faster.items():
            assert slower[name].margin >= result.margin - 1e-9, f"{name} shrinks at {mhz} MHz"


def test_real_budget_every_fixed_path_passes_at_32_mhz_or_is_pending():
    figures, derived, paths, reserve = timing.load(timing.DEFAULT_FIGURES)
    runs = [margins_at(mhz, figures, derived, paths, reserve) for mhz in FREQUENCIES_MHZ]
    at_32 = runs[0]
    fixed = [name for name in at_32 if all(abs(run[name].margin - at_32[name].margin) < 1e-9 for run in runs)]
    assert fixed, "the budget has no fixed path: the trend check is broken"
    for name in fixed:
        result = at_32[name]
        assert result.margin >= 0 or result.pending, f"{name}: {result.margin:.1f} ns at 32 MHz and not pending"
