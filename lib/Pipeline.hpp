#pragma once

#include <concepts>
#include <type_traits>
#include <utility>

struct RangeAdapters {};

template <typename Adapter, typename Range>
concept DataFlowAdapter =
    std::derived_from<std::remove_cvref_t<Adapter>, RangeAdapters>
    && requires(Adapter&& a, Range&& r) {
         { std::forward<Adapter>(a)(std::forward<Range>(r)) };
       };

template <typename Range, typename Adapter>
  requires DataFlowAdapter<Adapter, Range>
auto operator|(Range&& range, Adapter&& adapter) {
  return std::forward<Adapter>(adapter)(std::forward<Range>(range));
}