#pragma once

#include "Pipeline.hpp"
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>

template <typename BaseIterator, typename Function>
class TransformIterator {
 private:
  BaseIterator current;
  const Function* func_ptr;

 public:
  using iterator_category = std::forward_iterator_tag;
  using difference_type = std::ptrdiff_t;
  using value_type = std::remove_cvref_t<
      std::invoke_result_t<Function, decltype(*std::declval<BaseIterator>())>>;

  TransformIterator(BaseIterator first, const Function* func)
      : current(std::move(first)), func_ptr(func) {
  }

  decltype(auto) operator*() const {
    return std::invoke(*func_ptr, *current);
  }

  TransformIterator& operator++() {
    ++current;
    return *this;
  }

  bool operator==(const TransformIterator& other) const {
    return current == other.current;
  }

  bool operator!=(const TransformIterator& other) const {
    return current != other.current;
  }

  template <typename Sentinel>
  bool operator!=(const Sentinel& other) const {
    return current != other;
  }

  template <typename Sentinel>
  bool operator==(const Sentinel& other) const {
    return current == other;
  }
};

template <typename Range, typename Function>
class TransformView {
 private:
  std::decay_t<Range> base_range;
  Function function;

 public:
  template <typename R, typename F>
  TransformView(R&& range, F&& func)
      : base_range(std::forward<R>(range)), function(std::forward<F>(func)) {
  }

  auto begin() const {
    using std::begin;
    return TransformIterator(begin(base_range), &function);
  }

  auto end() const {
    using std::end;
    return end(base_range);
  }

  auto begin() {
    using std::begin;
    return TransformIterator(begin(base_range), &function);
  }

  auto end() {
    using std::end;
    return end(base_range);
  }
};

template <typename Function>
struct TransformAdapter : RangeAdapters {
  Function function;

  template <typename F>
  explicit TransformAdapter(F&& func) : function(std::forward<F>(func)) {
  }

  template <typename Range>
  auto operator()(Range&& range) && {
    return TransformView<std::decay_t<Range>, Function>(
        std::forward<Range>(range), std::move(function));
  }
};

template <typename Function>
inline auto Transform(Function&& function) {
  return TransformAdapter<std::decay_t<Function>>(
      std::forward<Function>(function));
}
