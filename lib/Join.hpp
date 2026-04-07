#pragma once

#include "Pipeline.hpp"
#include <functional>
#include <optional>
#include <type_traits>
#include <unordered_map>
#include <utility>

template <typename Key, typename Value>
struct KV {
  Key key;
  Value value;
  bool operator==(const KV&) const = default;
};

template <typename Left, typename Right>
struct JoinResult {
  Left left;
  std::optional<Right> right;
  bool operator==(const JoinResult&) const = default;
};

template <typename T>
struct is_kv_type : std::false_type {};

template <typename K, typename V>
struct is_kv_type<KV<K, V>> : std::true_type {};

template <typename T>
inline constexpr bool is_kv_v = is_kv_type<std::decay_t<T>>::value;

template <typename T>
struct extract_value {
  using type = T;
};

template <typename K, typename V>
struct extract_value<KV<K, V>> {
  using type = V;
};

struct DefaultSelector {
  template <typename T>
  decltype(auto) operator()(T&& obj) const {
    using Decayed = std::decay_t<T>;
    if constexpr (is_kv_v<Decayed>) {
      return obj.key;
    } else {
      return std::forward<T>(obj);
    }
  }
};

template <typename BaseIterator, typename Sentinel, typename LeftSelector,
          typename RightSelectorRetType, typename RightValue>
class JoinIterator {
 private:
  BaseIterator current;
  Sentinel end_it;
  const LeftSelector* sel_ptr;

  using um = std::unordered_map<RightSelectorRetType, RightValue>;
  const um* map_ptr;

 public:
  using iterator_category = std::forward_iterator_tag;
  using difference_type = std::ptrdiff_t;

  using LeftType = std::decay_t<typename extract_value<
      std::remove_cvref_t<std::iter_value_t<BaseIterator>>>::type>;
  using value_type = JoinResult<LeftType, RightValue>;

  JoinIterator(BaseIterator first, Sentinel last, const LeftSelector* ptr,
               const um* m_ptr)
      : current(std::move(first)), end_it(std::move(last)), sel_ptr(ptr),
        map_ptr(m_ptr) {
  }

  value_type operator*() const {
    auto&& item = *current;
    using T = std::remove_cvref_t<decltype(item)>;

    if constexpr (is_kv_v<T>) {
      auto key = std::invoke(*sel_ptr, item);
      auto left_val = item.value;
      using LValType = std::decay_t<decltype(left_val)>;

      auto it = map_ptr->find(key);
      if (it == map_ptr->end())
        return JoinResult<LValType, RightValue>{left_val, std::nullopt};
      return JoinResult<LValType, RightValue>{left_val,
                                              std::make_optional(it->second)};
    } else {
      using LValType = std::decay_t<decltype(item)>;
      auto key = std::invoke(*sel_ptr, item);

      auto it = map_ptr->find(key);
      if (it == map_ptr->end())
        return JoinResult<LValType, RightValue>{item, std::nullopt};
      return JoinResult<LValType, RightValue>{item,
                                              std::make_optional(it->second)};
    }
  }

  JoinIterator& operator++() {
    ++current;
    return *this;
  }

  bool operator==(const JoinIterator& other) const {
    return current == other.current;
  }
  template <typename S>
  bool operator==(const S& s) const {
    return current == s;
  }
  template <typename S>
  bool operator!=(const S& s) const {
    return current != s;
  }
};

template <typename LeftRange, typename RightRange, typename LeftSelector,
          typename RightSelector>
class JoinView {
 public:
  using RightItemType = decltype(*std::begin(std::declval<RightRange&>()));
  using RightValue = std::decay_t<
      typename extract_value<std::remove_cvref_t<RightItemType>>::type>;
  using RightSelectorRetType =
      std::decay_t<std::invoke_result_t<RightSelector, RightItemType>>;

 private:
  std::decay_t<LeftRange> left_range;
  std::decay_t<RightRange> right_range;
  std::decay_t<LeftSelector> left_selector;
  std::decay_t<RightSelector> right_selector;

  std::unordered_map<RightSelectorRetType, RightValue> map;

 public:
  template <typename LR, typename RR, typename LS, typename RS>
  JoinView(LR&& lr, RR&& rr, LS&& ls, RS&& rs)
      : left_range(std::forward<LR>(lr)), right_range(std::forward<RR>(rr)),
        left_selector(std::forward<LS>(ls)),
        right_selector(std::forward<RS>(rs)) {

    for (auto&& item : right_range) {
      auto key = std::invoke(right_selector, item);
      if constexpr (is_kv_v<std::remove_cvref_t<decltype(item)>>)
        map[key] = item.value;
      else
        map[key] = item;
    }
  }

  auto begin() {
    using std::begin;
    using std::end;
    auto b = begin(left_range);
    auto e = end(left_range);
    return JoinIterator<decltype(b), decltype(e), LeftSelector,
                        RightSelectorRetType, RightValue>(
        std::move(b), std::move(e), &left_selector, &map);
  }

  auto end() {
    using std::end;
    return end(left_range);
  }

  auto begin() const {
    using std::begin;
    using std::end;
    auto b = begin(left_range);
    auto e = end(left_range);
    return JoinIterator<decltype(b), decltype(e), LeftSelector,
                        RightSelectorRetType, RightValue>(
        std::move(b), std::move(e), &left_selector, &map);
  }

  auto end() const {
    using std::end;
    return end(left_range);
  }
};

template <typename RightRange, typename LeftSelector, typename RightSelector>
struct JoinAdapter : RangeAdapters {
  std::decay_t<RightRange> right_range;
  std::decay_t<LeftSelector> left_selector;
  std::decay_t<RightSelector> right_selector;

  template <typename RR, typename LS, typename RS>
  JoinAdapter(RR&& rr, LS&& ls, RS&& rs)
      : right_range(std::forward<RR>(rr)), left_selector(std::forward<LS>(ls)),
        right_selector(std::forward<RS>(rs)) {
  }

  template <typename LeftRange>
  auto operator()(LeftRange&& left_range) && {
    using LR = std::decay_t<LeftRange>;
    using RR = decltype(right_range);
    using LS = decltype(left_selector);
    using RS = decltype(right_selector);

    return JoinView<LR, RR, LS, RS>(
        std::forward<LeftRange>(left_range), std::move(right_range),
        std::move(left_selector), std::move(right_selector));
  }
};

template <typename RightRange>
auto Join(RightRange&& right) {
  using RR = std::decay_t<RightRange>;
  return JoinAdapter<RR, DefaultSelector, DefaultSelector>(
      std::forward<RightRange>(right), DefaultSelector{}, DefaultSelector{});
}

template <typename RightRange, typename LeftSelector, typename RightSelector>
auto Join(RightRange&& right, LeftSelector&& ls, RightSelector&& rs) {
  using RR = std::decay_t<RightRange>;
  using LS = std::decay_t<LeftSelector>;
  using RS = std::decay_t<RightSelector>;
  return JoinAdapter<RR, LS, RS>(std::forward<RightRange>(right),
                                 std::forward<LS>(ls), std::forward<RS>(rs));
}