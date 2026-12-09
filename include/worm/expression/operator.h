#ifndef WORM_EXPRESSION_OPERATOR_H
#define WORM_EXPRESSION_OPERATOR_H

#include <string>
#include <string_view>

#include "worm/parse/keywords.h"

namespace worm::expression {
enum class Operator {
  Addition,
  Subtraction,
  Multiplication,
  Equality,
  LogicalAnd,
  LogicalOr,
  LogicalXOR,
};

inline constexpr std::pair<std::string_view, Operator> operators[] {
  {parse::keywords::addition, Operator::Addition},
  {parse::keywords::subtraction, Operator::Subtraction},
  {parse::keywords::multiplication, Operator::Multiplication},
  {parse::keywords::equality, Operator::Equality},
  {parse::keywords::logical_and, Operator::LogicalAnd},
  {parse::keywords::logical_or, Operator::LogicalOr},
  {parse::keywords::logical_xor, Operator::LogicalXOR},
};

std::string evaluate(std::string_view lop, Operator op, std::string_view rop);
constexpr std::string to_string(Operator op);
constexpr std::string to_string(bool boolean);
} // namespace worm::expressions

#endif // WORM_EXPRESSION_OPERATOR_H
