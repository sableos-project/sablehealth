// SPDX-License-Identifier: Apache-2.0
//! Bounded native read-only summary normalization. No mutable global state.

/// Return validated display units, or -1 for missing/invalid input.
/// IDs match the existing widget catalog; distance is hundredths of a mile,
/// sleep is minutes asleep, heart rate is a daily average rounded to bpm.
#[no_mangle]
pub extern "C" fn sh_summary_value(id: i32, value: f64) -> i64 {
    if !value.is_finite() || value < 0.0 {
        return -1;
    }
    let range = match id {
        0 => 0.0..=1_000_000.0,
        1 => 1.0..=500.0,
        2 => 0.0..=1_440.0,
        7 => 0.0..=2_000_000_000.0,
        _ => return -1,
    };
    if !range.contains(&value) || (id != 1 && value.fract() != 0.0) {
        return -1;
    }
    if id == 7 {
        (value / 16_093.44).round() as i64
    } else {
        value.round() as i64
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn valid_summary_units_and_true_zero() {
        for (id, input, expected) in [
            (0, 0.0, 0),
            (0, 7420.0, 7420),
            (1, 73.6, 74),
            (2, 462.0, 462),
            (7, 1_609_344.0, 100),
            (7, 0.0, 0),
        ] {
            assert_eq!(sh_summary_value(id, input), expected);
        }
    }

    #[test]
    fn missing_and_invalid_never_become_zero() {
        for (id, input) in [
            (0, f64::NAN),
            (0, f64::INFINITY),
            (0, -1.0),
            (0, 0.5),
            (0, 1_000_001.0),
            (1, 0.0),
            (1, 501.0),
            (2, 1441.0),
            (7, 2_000_000_001.0),
            (99, 1.0),
        ] {
            assert_eq!(sh_summary_value(id, input), -1);
        }
    }
}
