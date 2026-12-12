#include "worm/expression/operator.h"

#include <charconv>
#include <format>
#include <string>
#include <string_view>

#include "worm/errors/err_info.h"
#include "worm/parse/keywords.h"
#include "worm/parse/parse_error.h"
#include "worm/parse/types.h"

namespace worm::expression {
std::string evaluate(std::string_view lop, Operator op, std::string_view rop) {
  if (op == Operator::Equality) {
    return lop == rop ? std::string {parse::keywords::true_constant}
                      : std::string {parse::keywords::false_constant};
  }

  if (
    (lop == parse::keywords::true_constant || lop == parse::keywords::false_constant)
    && (rop == parse::keywords::true_constant || rop == parse::keywords::false_constant)
  ) {
    bool lop_bool {lop == parse::keywords::true_constant ? true : false};
    bool rop_bool {rop == parse::keywords::true_constant ? true : false};

    switch (op) {
      case Operator::LogicalAnd: return to_string(lop_bool && rop_bool);
      case Operator::LogicalOr: return to_string(lop_bool || rop_bool);
      case Operator::LogicalXOR: return to_string(lop_bool ^ rop_bool);
      default:
    }
  }

  if (!parse::types::is_int(lop) || !parse::types::is_int(rop)) {
    throw parse::ParseError {errors::ErrInfo {.msg {std::format(
      "Error evaluating expression: arithmetic binary operator '{}' "
      "not defined for '{}' and '{}'",
      to_string(op),
      lop,
      rop
    )}}};
  }

  int lop_int;
  std::from_chars(lop.data(), lop.data() + lop.size(), lop_int);
  int rop_int;
  std::from_chars(rop.data(), rop.data() + rop.size(), rop_int);

  switch (op) {
    case Operator::Addition: return std::to_string(lop_int + rop_int);
    case Operator::Subtraction: return std::to_string(lop_int - rop_int);
    case Operator::Multiplication: return std::to_string(lop_int * rop_int);
    default:
      throw parse::ParseError {errors::ErrInfo {.msg {std::format(
        "Error evaluating expression: binary operator '{}' "
        "not defined for '{}' and '{}'",
        to_string(op),
        lop,
        rop
      )}}};
  }
}

constexpr std::string to_string(Operator op) {
  for (const auto& [name, enum_op] : operators) {
    if (enum_op == op) {
      return std::string {name};
    }
  }

  throw parse::ParseError {
    errors::ErrInfo {.msg {"Error converting operator to string!"}}
  };
}

constexpr std::string to_string(bool boolean) {
  return std::string {
    boolean ? parse::keywords::true_constant : parse::keywords::false_constant
  };
}
} // namespace worm::expression
