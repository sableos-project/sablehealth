// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>

extern "C" {
std::int32_t sh_widget_count();
const char *sh_widget_name(std::int32_t id);
const char *sh_widget_value(std::int32_t id, bool demo);
const char *sh_widget_detail(std::int32_t id, bool demo);
std::int32_t sh_widget_graph(std::int32_t id, bool demo);
std::int32_t sh_default_widget(std::int32_t slot);
bool sh_selection_valid(std::int32_t a, std::int32_t b, std::int32_t c, std::int32_t d);
std::int32_t sh_history_sample(std::int32_t series, std::int32_t index, bool demo);
std::int32_t sh_sleep_segment(std::int32_t index, std::int32_t field, bool demo);
const char *sh_provider_field(std::int32_t id, std::int32_t field);
std::int32_t sh_provider_kind(std::int32_t id);
double sh_zone_boundary(std::int32_t maximum, std::int32_t resting, std::int32_t band, bool upper);
std::int64_t sh_summary_value(std::int32_t id, double value);
const char *sh_source_text(std::int32_t id, std::int32_t field);
std::int32_t sh_source_limit(std::int32_t kind);
std::int32_t sh_range_option(int kind, int index);
std::int32_t sh_range_chunk_days(int id);
const char *sh_range_unit(int id);
std::int32_t sh_range_plot(int id);
std::int64_t sh_range_demo(int id, int index);
bool sh_day_valid(int offset);
bool sh_style_valid(int id, int style);
std::int32_t sh_style_default(int slot);
}
