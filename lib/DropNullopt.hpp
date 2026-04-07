#include "Pipeline.hpp"

template <typename BaseIterator, typename Sentinel>
class DropNulloptIterator {
 private:
  BaseIterator current;
  Sentinel end_it;

 public:
  DropNulloptIterator(BaseIterator first, BaseIterator last)
      : current((std::move(first))), end_it(std::move(last)) {
    JumpNext();
  }

  using OptType = decltype(*current);
  using DerefType = decltype(**current);
  using ReturnType = std::conditional_t<std::is_reference_v<OptType>, DerefType,
                                        std::remove_cvref_t<DerefType>>;
  decltype(auto) operator*() const {
    return **current;
  }

  DropNulloptIterator& operator++() {
    ++current;
    JumpNext();
    return *this;
  }

  bool operator==(const DropNulloptIterator& other) const {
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
    while (current != end_it and !(*current)) {
      ++current;
    }
  }
};

template <typename Range>
class DropNulloptView {
 private:
  std::decay_t<Range> base_range;

 public:
  template <typename R>
  DropNulloptView(R&& range) : base_range((std::forward<R>(range))) {
  }

  auto begin() {
    using std::begin;
    using std::end;
    auto b = begin(base_range);
    auto e = end(base_range);
    return DropNulloptIterator<decltype(b), decltype(e)>(std::move(b),
                                                         std::move(e));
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
    return DropNulloptIterator<decltype(b), decltype(e)>(std::move(b),
                                                         std::move(e));
  }

  auto end() const {
    using std::end;
    return end(base_range);
  }
};

struct DropNulloptAdapter : RangeAdapters {
  template <typename Range>
  auto operator()(Range&& range) const {
    return DropNulloptView<std::decay_t<Range>>(std::forward<Range>(range));
  }
};

inline auto DropNullopt() {
  return DropNulloptAdapter();
}