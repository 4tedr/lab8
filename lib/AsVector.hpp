#pragma once

#include "Pipeline.hpp"
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

struct AsVectorAdapter : RangeAdapters {
  template <typename Range>
  auto operator()(Range&& range) && {
    using ItemType = std::remove_cvref_t<decltype(*std::begin(range))>;

    std::vector<ItemType> output;

    if constexpr (requires { range.size(); }) {
      output.reserve(range.size());
    }

    using std::begin;
    using std::end;
    for (auto&& item : range) {
      output.emplace_back(std::forward<decltype(item)>(item));
    }

    return output;
  }
};

inline auto AsVector() {
  return AsVectorAdapter{};
}