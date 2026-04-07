#include "Pipeline.hpp"
#include <iostream>
#include <ostream>

struct OutAdapter : RangeAdapters {
  std::ostream& out;

  explicit OutAdapter(std::ostream& os = std::cout) : out(os) {
  }

  template <typename Range>
  void operator()(Range&& range) const {
    for (auto&& item : range)
      out << item;
  }
};

inline auto Out(std::ostream& out = std::cout) {
  return OutAdapter{out};
}