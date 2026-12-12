#ifndef WORM_PARSE_PARSE_H
#define WORM_PARSE_PARSE_H

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace worm::parse {
/*
 * @return: Returns `true` if given char can legally appear in
 * a .worm function signature, otherwise returns `false`
 */
[[nodiscard]]
bool is_signature_char(char);
/*
 * @return: Returns `true` if given char can legally belong to an
 * identifier in .worm
 */
[[nodiscard]]
bool is_identifier_char(char);
/*
 * @return: Returns `true` if given char holds a numeric semantic meaning
 * (characters needed to represent ints/floats in .worm)
 */
[[nodiscard]]
bool is_numeric_char(char);
/*
 * Parses parameters in the form "(x, y, z)" (spaces after the commas are ignored)
 * Constants are not allowed as parameters, only identifiers that only contain
 * alphabetical values
 *
 * @throw: throws if there is no outer-level pair of parentheses
 * or if any non-alphabetical chars are used in the identifier names
 * (no digits allowed either)
 *
 * @return: returns the identifiers inside the parentheses, the result should contain
 * all comma-separated values
 */
[[nodiscard]]
std::vector<std::string> parse_identifiers(std::string_view);
/*
 * Parses parameters like `worm::parse::parse_identifiers()`, just that
 * it also allows for string literals (expressions wrapped in `parse::types::str_delim`)
 * and numeric constants (like 42.67, 69)
 */
[[nodiscard]]
std::vector<std::string> parse_params(std::string_view, bool variadic = false);
/*
 * Counts the amount of chars from the beginning of the string view that belong to a
 * parameter that starts from the start of the string view
 *
 * A parameter can be an identifier, a string constant, a numeric constant
 *
 * Example:
 * "str", 45, this_is_the_next_identifier" -> param_len() would be 5
 */
[[nodiscard]]
std::size_t param_len(std::string_view, bool variadic = false);
/*
 * Counts the amount of chars from the beginning of the string view that belong to the
 * next identifier
 *
 * Example:
 * xyz, next_param -> `identifier_len()` would be 3
 */
[[nodiscard]]
std::size_t identifier_len(std::string_view);
/*
 * Counts the amount of chars from the beginning of the string view that belong to the
 * next numeric argument
 *
 * Example:
 * 5454.0545, next_param -> `number_len()` would be 9
 */
[[nodiscard]]
std::size_t number_len(std::string_view);
/*
 * Counts the amount of chars from the beginning of the string view that belong to a
 * string parameter
 * !INCLUDING! the wrapping string delimiters `worm::parse::types::str_delim`
 *
 * Example:
 * "xyz", next_param -> `string_len()` would be 5
 */
[[nodiscard]]
std::size_t string_len(std::string_view);
/*
 * Counts the amount of chars from the beginning of the string view that belong to an
 * indexed vararg parameter and returns the length along with the vararg parameter index
 *
 * Example:
 * vararg[5], next_param -> `vararg_len()` would be {9, 5}
 */
[[nodiscard]]
std::pair<std::size_t, std::size_t> vararg_len(std::string_view);
/*
 * Splits the left-hand-side and right-hand-side of an assignment into two parts
 *
 * @return: Returns the left hand side and right hand side as pair
 *
 * @throw: Throws `worm::parse::ParseError` if the assignment cannot be uniquely
 * determined
 */
[[nodiscard]]
std::pair<std::string, std::string> parse_assignment(const std::string&);
/*
 * Substitutes identifiers with their corresponding values from @param `vars`
 * and returns the resulting string as a copy
 */
[[nodiscard]]
std::string substitute(
  std::string_view haystack,
  const std::unordered_map<std::string, std::string>& vars
);
/*
 * Interpolates identifiers in @param `vars` into @param `haystack` for all identifiers
 * that are placed inside @param `left_delim` and @param `right_delim`
 *
 * @return: Returns the interpolated string as a copy
 */
[[nodiscard]]
std::string interpolate(
  std::string_view haystack,
  const std::unordered_map<std::string, std::string>& vars,
  char left_delim = '{',
  char right_delim = '}'
);
/*
 * @return: Returns the position of the first opening @param `left_delim` (exclusive)
 * and the corresponding closing @param `right_delim` (inclusive)
 * Doesn't count @param `left_delim`s or @param `right_delim`s that are
 * inside a string literal
 *
 * Example with '(' and ')' being the delimiters:
 * "Hello, world(this is (a ( thing) ) hello) that's the end"
 *              ^                           ^
 *              |                           |
 *           idx: 12                     idx: 40
 * On this test case, `enclosed_area()` would return {13, 40}
 *
 * Edge cases:
 * If there is no @param `left_delim` found, returns {std::string::npos,
 * std::string_npos} If there is no @param `right_delim` found, returns {first_idx,
 * std::string::npos}
 */
[[nodiscard]]
std::pair<std::size_t, std::size_t> enclosed_area(
  std::string_view haystack,
  char left_delim,
  char right_delim
);
} // namespace worm::parse
#endif // WORM_PARSE_PARSE_H
