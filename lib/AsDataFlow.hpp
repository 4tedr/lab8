#pragma once

#include "Pipeline.hpp"
#include <concepts>
#include <iterator>
#include <type_traits>
#include <utility>

template <typename Container>
class AsDataFlowView {
 private:
  Container data_;

 public:
  using container_type = std::remove_cvref_t<Container>;
  using value_type = typename container_type::value_type;
  using iterator = decltype(std::begin(std::declval<container_type&>()));
  using const_iterator =
      decltype(std::begin(std::declval<const container_type&>()));

  template <typename C>
    requires(!std::same_as<std::remove_cvref_t<C>, AsDataFlowView>)
  explicit AsDataFlowView(C&& c) : data_(std::forward<C>(c)) {
  }

  auto begin() const {
    using std::begin;
    return begin(data_);
  }

  auto end() const {
    using std::end;
    return end(data_);
  }

  auto begin() {
    using std::begin;
    return begin(data_);
  }

  auto end() {
    using std::end;
    return end(data_);
  }
};

struct AsDataFlowAdapter : RangeAdapters {
  template <typename Container>
  auto operator()(Container&& cont) const {
    return AsDataFlowView<std::decay_t<Container>>(
        std::forward<Container>(cont));
  }
};

template <typename Container>
auto AsDataFlow(Container&& cont) {
  return AsDataFlowView<Container>(std::forward<Container>(cont));
}