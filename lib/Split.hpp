#pragma once

#include "Pipeline.hpp"
#include <algorithm>
#include <istream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

struct SplitSentinel {};

template <typename FlowIterator, typename Sentinel>
class SplitIterator {
 private:
  FlowIterator flow_current;
  Sentinel flow_end;

  using FlowYieldType = decltype(*std::declval<FlowIterator&>());
  using StreamValueType = std::remove_cvref_t<FlowYieldType>;

  std::optional<StreamValueType> owned_stream;

  std::istream* current_stream = nullptr;

  const std::vector<char>* div_ptr;
  std::string bucket = "";

 public:
  using iterator_category = std::input_iterator_tag;
  using value_type = std::string;
  using difference_type = std::ptrdiff_t;
  using pointer = const std::string*;
  using reference = const std::string&;

  explicit SplitIterator(FlowIterator cur, Sentinel end,
                         const std::vector<char>* d)
      : flow_current(std::move(cur)), flow_end(std::move(end)), div_ptr(d) {
    FillBucket();
  }

  decltype(auto) operator*() const {
    return bucket;
  }

  SplitIterator& operator++() {
    FillBucket();
    return *this;
  }

  bool operator==(const SplitIterator& other) const {
    return flow_current == other.flow_current;
  }

  bool operator!=(const SplitIterator& other) const {
    return !(*this == other);
  }

  friend bool operator==(const SplitIterator& it, SplitSentinel) {
    return it.flow_current == it.flow_end && it.bucket.empty();
  }

  friend bool operator!=(const SplitIterator& it, SplitSentinel s) {
    return !(it == s);
  }

 private:
  void FillBucket() {
    bucket.clear();

    while (flow_current != flow_end) {
      if (current_stream == nullptr) {
        if constexpr (std::is_lvalue_reference_v<decltype(*flow_current)>) {
          current_stream = &(*flow_current);
        } else {
          owned_stream.emplace(std::move(*flow_current));
          current_stream = &(*owned_stream);
        }
      }

      char ch;
      while (current_stream->get(ch)) {
        if (in_vec(ch)) {
          return;
        }
        bucket += ch;
      }

      current_stream = nullptr;
      owned_stream.reset();
      ++flow_current;

      if (!bucket.empty())
        return;
    }
  }

  inline bool in_vec(char ch) const {
    return std::binary_search(div_ptr->begin(), div_ptr->end(), ch);
  }
};

template <typename Range>
class SplitView {
 private:
  std::decay_t<Range> base_range;
  using vc = std::vector<char>;
  vc dividers;

 public:
  template <typename R>
  SplitView(R&& range, vc d)
      : base_range(std::forward<R>(range)), dividers(std::move(d)) {
    std::sort(dividers.begin(), dividers.end());
  }

  auto begin() {
    using std::begin;
    using std::end;
    auto b = begin(base_range);
    auto e = end(base_range);
    return SplitIterator<decltype(b), decltype(e)>(std::move(b), std::move(e),
                                                   &dividers);
  }

  auto end() {
    return SplitSentinel{};
  }

  auto begin() const {
    using std::begin;
    using std::end;
    auto b = begin(base_range);
    auto e = end(base_range);
    return SplitIterator<decltype(b), decltype(e)>(std::move(b), std::move(e),
                                                   &dividers);
  }

  auto end() const {
    return SplitSentinel{};
  }
};

struct SplitAdapter : RangeAdapters {
  using vc = std::vector<char>;
  vc dividers;

  explicit SplitAdapter(vc&& div) : dividers(std::move(div)) {
  }

  template <typename Range>
  auto operator()(Range&& range) && {
    return SplitView<std::decay_t<Range>>(std::forward<Range>(range),
                                          std::forward<vc>(dividers));
  }

  template <typename Range>
  auto operator()(Range&& range) const& {
    return SplitView<std::decay_t<Range>>(std::forward<Range>(range), dividers);
  }
};

inline auto Split(std::vector<char> vector) {
  return SplitAdapter(std::move(vector));
}

inline auto Split(std::string_view delims) {
  return SplitAdapter(std::vector<char>(delims.begin(), delims.end()));
}