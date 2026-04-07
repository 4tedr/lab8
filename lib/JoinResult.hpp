#include <optional>

template <typename Left, typename Right>
struct JoinResult {
  Left left;
  std::optional<Right> right;
};