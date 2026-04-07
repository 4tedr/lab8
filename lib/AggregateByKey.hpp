#pragma once

#include "Pipeline.hpp"
#include <functional>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

template <typename Range, typename Initial, typename Aggregator,
          typename Selector>
class AggregateView {
 public:
  using ElementType = decltype(*std::declval<Range>().begin());
  using KeyType = std::decay_t<std::invoke_result_t<Selector, ElementType>>;
  using InitialType = std::decay_t<Initial>;

 private:
  std::vector<std::pair<KeyType, InitialType>> results_;

 public:
  template <typename R, typename I, typename A, typename S>
  AggregateView(R&& range, I&& init, A&& agreg, S&& sel) {

    std::vector<KeyType> order;
    std::unordered_map<KeyType, InitialType> temp_map;

    for (auto&& item : range) {
      auto key = std::invoke(sel, item);

      auto [it, inserted] = temp_map.try_emplace(key, init);

      if (inserted) {
        order.push_back(key);
      }

      std::invoke(agreg, item, it->second);
    }

    results_.reserve(order.size());
    for (auto& key : order) {
      results_.emplace_back(std::move(key), std::move(temp_map.at(key)));
    }
  }

  auto begin() const {
    return results_.begin();
  }
  auto end() const {
    return results_.end();
  }
};

template <typename Initial, typename Aggregator, typename Selector>
struct AggregateAdapter : RangeAdapters {
  Initial initial;
  Aggregator aggregator;
  Selector selector;

  template <typename I, typename A, typename S>
  explicit AggregateAdapter(I&& init, A&& agreg, S&& sel)
      : initial(std::forward<I>(init)), aggregator(std::forward<A>(agreg)),
        selector(std::forward<S>(sel)) {
  }

  template <typename Range>
  auto operator()(Range&& range) && {
    return AggregateView<std::decay_t<Range>, Initial, Aggregator, Selector>(
        std::forward<Range>(range), std::move(initial), std::move(aggregator),
        std::move(selector));
  }
};

template <typename Initial, typename Aggregator, typename Selector>
auto AggregateByKey(Initial&& init, Aggregator&& agreg, Selector&& sel) {
  return AggregateAdapter<std::decay_t<Initial>, std::decay_t<Aggregator>,
                          std::decay_t<Selector>>(
      std::forward<Initial>(init), std::forward<Aggregator>(agreg),
      std::forward<Selector>(sel));
}