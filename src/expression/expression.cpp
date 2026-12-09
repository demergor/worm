#include "worm/expression/expression.h"

#include <string>
#include <string_view>
#include <utility>

#include "worm/errors/err_info.h"
#include "worm/expression/operator.h"
#include "worm/parse/parse.h"
#include "worm/parse/parse_error.h"
#include "worm/util/string.h"

namespace worm::expression {
std::string evaluate(std::string_view sv) {
  sv = util::string::trimmed_view(sv);
  std::string enclosed {""};

  if (sv.front() == '(') {
    auto [left, right] {parse::enclosed_area(sv, '(', ')')};
    if (right == std::string::npos) {
      throw parse::ParseError {
        errors::ErrInfo {.msg {"Error evaluating expression: contains unclosed '('!"}}
      };
    }

    enclosed = evaluate({sv.begin() + left, sv.begin() + right});
    sv = {sv.begin() + right + 1, sv.end()};
  }

  std::pair leftmost {Operator::Equality, std::string::npos};
  for (const auto& [op_name, op] : operators) {
    auto found {util::string::find_not_quoted(sv, op_name)};
    if (found != std::string::npos || found < leftmost.second) {
      leftmost = {op, found};
    }
  }

  if (leftmost.second == std::string::npos) {
    return std::string {sv};
  }

  auto lhs {
    enclosed.empty() ? std::string_view {sv.begin(), sv.begin() + leftmost.second}
                     : enclosed
  };

  return evaluate(
    lhs,
    leftmost.first,
    evaluate({sv.begin() + leftmost.second + 1, sv.end()})
  );
}
} // namespace worm::expression
