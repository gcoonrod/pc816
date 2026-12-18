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
    figures, indexes = write(tmp_path, figures_toml)
    out = io.StringIO()
    status = timing.run(figures, indexes, out=out)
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
