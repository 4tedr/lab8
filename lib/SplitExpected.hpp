#pragma once

#include "Pipeline.hpp"
#include <iterator>
#include <memory>
#include <queue>
#include <type_traits>
#include <utility>

enum IterType { EXPECTED_ITER, UNEXPECTED_ITER };

template <typename Range, typename T, typename E>
class SharedState {
 private:
  Range base_range;
  decltype(std::begin(std::declval<Range&>())) current;
  decltype(std::end(std::declval<Range&>())) end_it;

  std::queue<T> exp_queue;
  std::queue<E> unexp_queue;

 public:
  bool source_exhausted = false;

  using expected_type = T;
  using unexpected_type = E;

  explicit SharedState(Range&& r)
      : base_range(std::forward<Range>(r)), current(std::begin(base_range)),
        end_it(std::end(base_range)) {
  }

  bool IsExpQueueEmpty() const {
    return exp_queue.empty();
  }
  bool IsUnexpQueueEmpty() const {
    return unexp_queue.empty();
  }

  T& GetExpected() {
    return exp_queue.front();
  }
  E& GetUnexpected() {
    return unexp_queue.front();
  }

  void IncreaseExpected() {
    if (!exp_queue.empty())
      exp_queue.pop();
    FillExpected();
  }

  void IncreaseUnexpected() {
    if (!unexp_queue.empty())
      unexp_queue.pop();
    FillUnexpected();
  }

  void FillExpected() {
    if (!exp_queue.empty())
      return;
    while (current != end_it) {
      auto item = std::move(*current);
      ++current;
      if (item.has_value()) {
        exp_queue.push(std::move(item.value()));
        return;
      }
      unexp_queue.push(std::move(item.error()));
    }
    source_exhausted = true;
  }

  void FillUnexpected() {
    if (!unexp_queue.empty())
      return;
    while (current != end_it) {
      auto item = std::move(*current);
      ++current;
      if (!item.has_value()) {
        unexp_queue.push(std::move(item.error()));
        return;
      }
      exp_queue.push(std::move(item.value()));
    }
    source_exhausted = true;
  }
};

template <typename State, IterType Type>
class SplitExpectedIterator {
 private:
  std::shared_ptr<State> state_ptr;

 public:
  using iterator_category = std::forward_iterator_tag;
  using difference_type = std::ptrdiff_t;
  using value_type =
      std::conditional_t<Type == EXPECTED_ITER, typename State::expected_type,
                         typename State::unexpected_type>;
  using pointer = value_type*;
  using reference = value_type&;

  SplitExpectedIterator(std::shared_ptr<State> ptr)
      : state_ptr(std::move(ptr)) {
    if (state_ptr) {
      if constexpr (Type == EXPECTED_ITER)
        state_ptr->FillExpected();
      else
        state_ptr->FillUnexpected();
    }
  }

  SplitExpectedIterator() : state_ptr(nullptr) {
  }

  decltype(auto) operator*() {
    if constexpr (Type == EXPECTED_ITER)
      return state_ptr->GetExpected();
    else
      return state_ptr->GetUnexpected();
  }

  SplitExpectedIterator& operator++() {
    if constexpr (Type == EXPECTED_ITER)
      state_ptr->IncreaseExpected();
    else
      state_ptr->IncreaseUnexpected();
    return *this;
  }

  bool operator!=(const SplitExpectedIterator& other) const {
    if (!state_ptr)
      return other.state_ptr != nullptr;
    if (!other.state_ptr) {
      if constexpr (Type == EXPECTED_ITER)
        return !state_ptr->source_exhausted || !state_ptr->IsExpQueueEmpty();
      else
        return !state_ptr->source_exhausted || !state_ptr->IsUnexpQueueEmpty();
    }
    return state_ptr != other.state_ptr;
  }

  bool operator==(const SplitExpectedIterator& other) const {
    return !(*this != other);
  }
};

template <typename State, IterType Type>
class SplitExpectedView {
 private:
  std::shared_ptr<State> shared_state;

 public:
  SplitExpectedView(std::shared_ptr<State> s) : shared_state(std::move(s)) {
  }
  auto begin() const {
    return SplitExpectedIterator<State, Type>(shared_state);
  }
  auto end() const {
    return SplitExpectedIterator<State, Type>();
  }
};

struct SplitExpectedAdapter : RangeAdapters {
  template <typename Range>
  auto operator()(Range&& range) {
    using RangeT = std::decay_t<Range>;
    using ExpType = std::remove_cvref_t<decltype(*std::begin(range))>;
    using T = typename ExpType::value_type;
    using E = typename ExpType::error_type;

    using StateT = SharedState<RangeT, T, E>;

    auto shared_state = std::make_shared<StateT>(std::forward<Range>(range));

    return std::make_pair(
        SplitExpectedView<StateT, UNEXPECTED_ITER>(shared_state),
        SplitExpectedView<StateT, EXPECTED_ITER>(shared_state));
  }
};

inline auto SplitExpected() {
  return SplitExpectedAdapter{};
}