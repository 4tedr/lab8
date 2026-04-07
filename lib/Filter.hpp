#pragma once

#include "Pipeline.hpp"
#include <algorithm>
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>

template <typename BaseIterator, typename Sentinel, typename Predicate>
class FilterIterator {
 private:
  BaseIterator current;
  Sentinel end_it;
  const Predicate* pred_ptr;

 public:
  using iterator_category = std::forward_iterator_tag;
  using value_type = std::iter_value_t<BaseIterator>;
  using difference_type = std::ptrdiff_t;

  FilterIterator(BaseIterator first, Sentinel last, const Predicate* pred)
      : current(std::move(first)), end_it(std::move(last)), pred_ptr(pred) {
    JumpNext();
  }

  decltype(auto) operator*() const {
    return *current;
  }

  FilterIterator& operator++() {
    ++current;
    JumpNext();
    return *this;
  }

  bool operator==(const FilterIterator& other) const {
    return current == other.current;
  }

  template <typename S>
  bool operator==(const S& s) const {
    return current == s;
  }

  template <typename S>
  bool operator!=(const S& s) const {
    return !(current == s);
  }

 private:
  void JumpNext() {
    while (current != end_it and !std::invoke(*pred_ptr, *current))
      ++current;
  }
};

template <typename Range, typename Predicate>
class FilterView {
 private:
  std::decay_t<Range> base_range;
  Predicate predicate;

 public:
  template <typename R, typename P>
  FilterView(R&& range, P&& pred)
      : base_range(std::forward<R>(range)), predicate(std::forward<P>(pred)) {
  }

  auto begin() {
    using std::begin;
    using std::end;
    auto b = begin(base_range);
    auto e = end(base_range);
    return FilterIterator<decltype(b), decltype(e), Predicate>(
        std::move(b), std::move(e), &predicate);
  }

  auto end() {
    using std::end;
    return end(base_range);
  }

  auto begin() const {
    using std::begin;
    using std::end;
    auto b = begin(base_range);
    auto e = end(base_range);
    return FilterIterator<decltype(b), decltype(e), Predicate>(
        std::move(b), std::move(e), &predicate);
  }

  auto end() const {
    using std::end;
    return end(base_range);
  }
};

template <typename Predicate>
struct FilterAdapter : RangeAdapters {
  Predicate predicate;

  template <typename P>
  explicit FilterAdapter(P&& pred) : predicate(std::forward<P>(pred)) {
  }

  template <typename Range>
  auto operator()(Range&& range) && {
    return FilterView<std::decay_t<Range>, Predicate>(
        std::forward<Range>(range), std::move(predicate));
  }
};

template <typename Predicate>
inline auto Filter(Predicate&& func) {
  return FilterAdapter<std::decay_t<Predicate>>(std::forward<Predicate>(func));
}
