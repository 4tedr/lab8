#pragma once

#include "Pipeline.hpp"
#include <fstream>
#include <iterator>
#include <type_traits>
#include <utility>

template <typename Iterator>
class OpenFilesIterator {
 private:
  Iterator current;

 public:
  using iterator_category = std::input_iterator_tag;
  using value_type = std::ifstream;
  using difference_type = std::ptrdiff_t;

  explicit OpenFilesIterator(Iterator cur) : current(std::move(cur)) {
  }

  std::ifstream operator*() const {
    return std::ifstream(*current);
  }

  OpenFilesIterator& operator++() {
    ++current;
    return *this;
  }

  bool operator!=(const OpenFilesIterator& other) const {
    return current != other.current;
  }

  bool operator==(const OpenFilesIterator& other) const {
    return current == other.current;
  }

  template <typename Sentinel>
  bool operator==(const Sentinel& s) const {
    return current == s;
  }

  template <typename Sentinel>
  bool operator!=(const Sentinel& s) const {
    return current != s;
  }
};

template <typename Range>
class OpenFilesView {
 private:
  std::decay_t<Range> base_range;

 public:
  template <typename R>
  OpenFilesView(R&& range) : base_range((std::forward<R>(range))) {
  }

  auto begin() {
    using std::begin;
    return OpenFilesIterator<decltype(begin(base_range))>(begin(base_range));
  }

  auto end() {
    using std::end;
    return end(base_range);
  }

  auto begin() const {
    using std::begin;
    return OpenFilesIterator<decltype(begin(base_range))>(begin(base_range));
  }

  auto end() const {
    using std::end;
    return end(base_range);
  }
};

struct OpenFilesAdapter : RangeAdapters {
  template <typename Range>

  auto operator()(Range&& range) && {
    return OpenFilesView<std::decay_t<Range>>(std::forward<Range>(range));
  }
};

inline auto OpenFiles() {
  return OpenFilesAdapter();
}
