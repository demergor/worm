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

    if (sv.empty()) {
      return enclosed;
    }
  }

  std::pair leftmost {Operator::Equality, std::string::npos};
  std::string_view sv_shifted {sv.begin() + 1, sv.end()};

  for (const auto& [op_name, op] : operators) {
    auto found {util::string::find_not_quoted(op_name, sv_shifted)};
    if (found != std::string::npos && found < leftmost.second) {
      leftmost = {op, found + 1};
    }
  }

  if (leftmost.second == std::string::npos) {
    return std::string {sv};
  }

  auto lhs {
    enclosed.empty() ? std::string_view {sv.begin(), sv.begin() + leftmost.second}
                     : enclosed
  };

  auto res = evaluate(
    util::string::trimmed_view(lhs),
    leftmost.first,
    evaluate(
      util::string::trimmed_view(
        std::string_view {
          sv.begin() + leftmost.second + 1
            + operators[static_cast<std::size_t>(leftmost.first)].first.size(),
          sv.end()
        }
      )
    )
  );

  return res;
}
} // namespace worm::expression
