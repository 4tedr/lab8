#pragma once

#include "Pipeline.hpp"
#include <iostream>
#include <iterator>
#include <ostream>
#include <string>
#include <utility>

struct WriteAdapter : RangeAdapters {
  std::ostream& out;
  std::string divider;

  explicit WriteAdapter(std::ostream& os, std::string d)
      : out(os), divider(std::move(d)) {
  }

  template <typename Range>
  auto operator()(Range&& range) const {
    auto it = std::begin(range);
    auto last = std::end(range);

    for (; it != last; ++it) {
      out << *it;

      if (!divider.empty()) {
        out << divider;
      }
    }

    return std::forward<Range>(range);
  }
};

inline auto Write(std::ostream& out, std::string divider = "") {
  return WriteAdapter{out, std::move(divider)};
}

inline auto Write(std::string divider = "") {
  return WriteAdapter{std::cout, std::move(divider)};
}

inline auto Write(std::ostream& out, char divider) {
  return Write(out, std::string(1, divider));
}

inline auto Write(char divider) {
  return Write(std::string(1, divider));
}