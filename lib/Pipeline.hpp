#pragma once
#include <concepts>
#include <type_traits>
#include <utility>

struct RangeAdapters {};

template <typename Range, typename Adapter>
  requires std::derived_from<std::decay_t<RangeAdapters>, RangeAdapters>
auto operator|(Range&& range, Adapter&& adapter) {
  return std::forward<Adapter>(adapter)(std::forward<Range>(range));
}