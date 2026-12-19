//! Tests of the pin-table check (task 2.5), and the check itself on `logic/`.

mod common;

use pc816_gal::{pintable, pld};

fn fixture_tables() -> std::collections::BTreeMap<String, Vec<pintable::Row>> {
    pintable::tables(&std::fs::read_to_string(common::fixtures().join("pintable.md")).unwrap())
}

fn fixture_source() -> String {
    std::fs::read_to_string(common::fixtures().join("simple16.pld")).unwrap()
}

#[test]
fn a_matching_table_passes() {
    let p = pld::parse(&fixture_source()).unwrap();
    let t = fixture_tables();
    assert_eq!(pintable::check("simple16.pld", &p, t.get("simple16.pld")), Vec::<String>::new());
}

#[test]
fn a_pin_renamed_in_the_source_fails_and_is_named() {
    let src = fixture_source().replace(" YAND ", " YAND2 ");
    let p = pld::parse(&src).unwrap();
    let errs = pintable::check("simple16.pld", &p, fixture_tables().get("simple16.pld"));
    assert_eq!(errs.len(), 1, "{errs:?}");
    assert!(errs[0].contains("simple16.pld") && errs[0].contains("pin 14") && errs[0].contains("YAND2"), "{errs:?}");
}

#[test]
fn a_missing_row_and_a_missing_section_fail() {
    let p = pld::parse(&fixture_source()).unwrap();
    let mut t = fixture_tables();
    t.get_mut("simple16.pld").unwrap().retain(|r| r.pin != 13);
    let errs = pintable::check("simple16.pld", &p, t.get("simple16.pld"));
    assert!(errs.iter().any(|e| e.contains("pin 13") && e.contains("missing")), "{errs:?}");
    let errs = pintable::check("other.pld", &p, None);
    assert!(errs[0].contains("other.pld") && errs[0].contains("no section"), "{errs:?}");
}

#[test]
fn a_wrong_direction_fails() {
    let p = pld::parse(&fixture_source()).unwrap();
    let mut t = fixture_tables();
    for r in t.get_mut("simple16.pld").unwrap() {
        if r.pin == 10 {
            r.dir = "in".into();
        }
    }
    let errs = pintable::check("simple16.pld", &p, t.get("simple16.pld"));
    assert!(errs.iter().any(|e| e.contains("pin 10")), "{errs:?}");
}

/// The real check: every `logic/*.pld` against `logic/README.md`.
#[test]
fn logic_readme_pin_tables_match_the_sources() {
    let errs = pintable::check_logic();
    assert!(errs.is_empty(), "\n{}", errs.join("\n"));
}
