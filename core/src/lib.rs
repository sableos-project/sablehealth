// SPDX-License-Identifier: Apache-2.0
//! SH-N0 presentation contract. No network, storage, account, or real health data.
#![forbid(unsafe_op_in_unsafe_fn)]

use std::ffi::{c_char, CStr};

struct Widget {
    name: &'static CStr,
    sample: Option<(&'static CStr, &'static CStr)>,
    graph: i32,
}

// Fixed IDs are part of the UI contract. Graph 1 = progress; 2 = sleep stages.
static WIDGETS: [Widget; 20] = [
    Widget {
        name: c"Steps",
        sample: Some((c"7,420", c"of 9,000 · Demo")),
        graph: 1,
    },
    Widget {
        name: c"Heart rate",
        sample: Some((c"74 bpm", c"Latest sample · Demo")),
        graph: 0,
    },
    Widget {
        name: c"Sleep duration",
        sample: Some((c"7h 42m", c"Last night · Demo")),
        graph: 0,
    },
    Widget {
        name: c"Sleep stages",
        sample: Some((c"7h 42m", c"Last night · Demo")),
        graph: 2,
    },
    Widget {
        name: c"Resting heart rate",
        sample: Some((c"61 bpm", c"Resting · Demo")),
        graph: 0,
    },
    Widget {
        name: c"HRV",
        sample: Some((c"43 ms", c"Overnight · Demo")),
        graph: 0,
    },
    Widget {
        name: c"Active minutes",
        sample: Some((c"42 min", c"Demo")),
        graph: 0,
    },
    Widget {
        name: c"Distance",
        sample: Some((c"3.4 mi", c"Demo")),
        graph: 0,
    },
    Widget {
        name: c"Calories burned",
        sample: Some((c"512 kcal", c"Demo")),
        graph: 0,
    },
    Widget {
        name: c"Exercise sessions",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Sleep schedule",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Respiratory rate",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"SpO₂",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Skin temperature variation",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Heart rate zones",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Cardio fitness",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Weekly activity goal",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Readiness",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Personal baseline",
        sample: None,
        graph: 0,
    },
    Widget {
        name: c"Data freshness details",
        sample: None,
        graph: 0,
    },
];

const DEFAULTS: [i32; 4] = [0, 1, 3, 5];
const STEPS_HISTORY: [i32; 7] = [4100, 6800, 9000, 7300, 7050, 5900, 7420];
const RESTING_HISTORY: [i32; 7] = [64, 66, 62, 61, 63, 60, 61];
// Chronological synthetic segments (minutes, stage code). Not physiology.
const SLEEP_SEGMENTS: [(i32, i32); 6] = [(60, 1), (84, 2), (90, 1), (48, 3), (132, 1), (48, 3)];

fn find(id: i32) -> Option<&'static Widget> {
    usize::try_from(id)
        .ok()
        .and_then(|index| WIDGETS.get(index))
}

#[no_mangle]
pub extern "C" fn sh_widget_count() -> i32 {
    WIDGETS.len() as i32
}

fn widget_name(id: i32) -> &'static CStr {
    find(id).map_or(c"Unavailable", |item| item.name)
}

fn widget_value(id: i32, demo: bool) -> &'static CStr {
    let value = if demo {
        let sample = find(id).and_then(|item| item.sample);
        sample.map(|value| value.0)
    } else {
        None
    };
    value.unwrap_or(c"—")
}

fn widget_detail(id: i32, demo: bool) -> &'static CStr {
    match (find(id), demo) {
        (None, _) => c"Unknown widget",
        (Some(item), true) => item.sample.map_or(c"No demo sample", |sample| sample.1),
        (Some(_), false) => c"Not synced",
    }
}

#[no_mangle]
pub extern "C" fn sh_widget_name(id: i32) -> *const c_char {
    widget_name(id).as_ptr()
}

#[no_mangle]
pub extern "C" fn sh_widget_value(id: i32, demo: bool) -> *const c_char {
    widget_value(id, demo).as_ptr()
}

#[no_mangle]
pub extern "C" fn sh_widget_detail(id: i32, demo: bool) -> *const c_char {
    widget_detail(id, demo).as_ptr()
}

#[no_mangle]
pub extern "C" fn sh_widget_graph(id: i32, demo: bool) -> i32 {
    if demo {
        find(id).map_or(0, |item| item.graph)
    } else {
        0
    }
}

#[no_mangle]
pub extern "C" fn sh_default_widget(slot: i32) -> i32 {
    usize::try_from(slot)
        .ok()
        .and_then(|index| DEFAULTS.get(index).copied())
        .unwrap_or(-1)
}

#[no_mangle]
pub extern "C" fn sh_selection_valid(a: i32, b: i32, c: i32, d: i32) -> bool {
    let ids = [a, b, c, d];
    let valid_ids = ids.iter().all(|id| find(*id).is_some());
    let distinct = ids.iter().enumerate().all(|(i, id)| !ids[..i].contains(id));
    valid_ids && distinct
}

#[no_mangle]
pub extern "C" fn sh_history_sample(series: i32, index: i32, demo: bool) -> i32 {
    if !demo {
        return -1;
    }
    let values = match series {
        0 => &STEPS_HISTORY,
        1 => &RESTING_HISTORY,
        _ => return -1,
    };
    usize::try_from(index)
        .ok()
        .and_then(|i| values.get(i).copied())
        .unwrap_or(-1)
}

#[no_mangle]
pub extern "C" fn sh_sleep_segment(index: i32, field: i32, demo: bool) -> i32 {
    if !demo {
        return -1;
    }
    let segment = usize::try_from(index)
        .ok()
        .and_then(|i| SLEEP_SEGMENTS.get(i).copied());
    match (segment, field) {
        (Some((duration, _)), 0) => duration,
        (Some((_, stage)), 1) => stage,
        _ => -1,
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn catalog_and_values_are_explicit() {
        assert_eq!(sh_widget_count(), 20);
        for (id, item) in WIDGETS.iter().enumerate() {
            let id = id as i32;
            assert_eq!(widget_name(id), item.name);
            assert_eq!(widget_value(id, false), c"—");
            assert_eq!(widget_detail(id, false), c"Not synced");
            assert!(!sh_widget_name(id).is_null());
            assert!(!sh_widget_value(id, false).is_null());
            assert!(!sh_widget_detail(id, false).is_null());
            assert_eq!(sh_widget_graph(id, false), 0);
            let sample = item.sample.unwrap_or((c"—", c"No demo sample"));
            assert_eq!(widget_value(id, true), sample.0);
            assert_eq!(widget_detail(id, true), sample.1);
            assert_eq!(sh_widget_graph(id, true), item.graph);
        }
        for id in [i32::MIN, -1, 20, i32::MAX] {
            assert_eq!(widget_name(id), c"Unavailable");
            assert_eq!(widget_value(id, true), c"—");
            assert_eq!(widget_detail(id, true), c"Unknown widget");
            assert_eq!(sh_widget_graph(id, true), 0);
        }
    }

    #[test]
    fn defaults_and_selection_are_bounded() {
        for (slot, expected) in DEFAULTS.iter().enumerate() {
            assert_eq!(sh_default_widget(slot as i32), *expected);
        }
        assert_eq!(sh_default_widget(-1), -1);
        assert_eq!(sh_default_widget(4), -1);
        assert!(sh_selection_valid(0, 1, 3, 5));
        assert!(sh_selection_valid(19, 18, 17, 16));
        assert!(!sh_selection_valid(0, 1, 3, 3));
        assert!(!sh_selection_valid(-1, 1, 3, 5));
        assert!(!sh_selection_valid(0, 1, 3, 20));
    }

    #[test]
    fn history_and_stages_are_demo_only_and_bounded() {
        for (i, value) in STEPS_HISTORY.iter().enumerate() {
            assert_eq!(sh_history_sample(0, i as i32, true), *value);
            assert_eq!(sh_history_sample(1, i as i32, true), RESTING_HISTORY[i]);
            assert_eq!(sh_history_sample(0, i as i32, false), -1);
        }
        assert_eq!(sh_history_sample(9, 0, true), -1);
        assert_eq!(sh_history_sample(0, -1, true), -1);
        assert_eq!(sh_history_sample(0, 7, true), -1);
        let mut total = 0;
        for (i, (duration, stage)) in SLEEP_SEGMENTS.iter().enumerate() {
            assert_eq!(sh_sleep_segment(i as i32, 0, true), *duration);
            assert_eq!(sh_sleep_segment(i as i32, 1, true), *stage);
            assert_eq!(sh_sleep_segment(i as i32, 0, false), -1);
            total += duration;
        }
        assert_eq!(total, 462);
        assert_eq!(sh_sleep_segment(-1, 0, true), -1);
        assert_eq!(sh_sleep_segment(6, 1, true), -1);
        assert_eq!(sh_sleep_segment(0, 2, true), -1);
    }
}
