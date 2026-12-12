#include "worm/parse/parse.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

#include "worm/errors/err_info.h"
#include "worm/errors/interpreter_error.h"
#include "worm/parse/keywords.h"
#include "worm/parse/parse_error.h"
#include "worm/parse/types.h"
#include "worm/util/string.h"

namespace worm::parse {
std::size_t identifier_len(std::string_view sv) {
  std::size_t len {0};
  while (len < sv.size() && parse::is_identifier_char(sv[len])) {
    ++len;
  }

  return len;
}

std::size_t number_len(std::string_view sv) {
  std::size_t len {0};
  while (len < sv.size() && parse::is_numeric_char(sv[len])) {
    ++len;
  }

  return len;
}

std::size_t string_len(std::string_view sv) {
  if (sv.empty()) {
    return 0;
  }

  bool in_str {sv[0] == parse::types::str_delim};
  std::size_t len {1};

  while (in_str && len < sv.size()) {
    if (sv[len - 1] != '\\' && sv[len] == parse::types::str_delim) {
      in_str = false;
    }

    ++len;
  }

  return len;
}

std::size_t param_len(std::string_view sv, bool variadic) {
  if (sv.empty()) {
    return 0;
  }

  if (parse::is_identifier_char(sv[0])) {
    return variadic ? std::max(vararg_len(sv).first, identifier_len(sv))
                    : identifier_len(sv);
  } else if (parse::is_numeric_char(sv[0])) {
    return number_len(sv);
  } else if (sv[0] == parse::types::str_delim) {
    return string_len(sv);
  } else {
    return 0;
  }
}

bool is_identifier_char(char ch) {
  auto uch {static_cast<unsigned char>(ch)};
  return std::isalpha(uch) || uch == '_';
}

bool is_signature_char(char ch) {
  auto uch {static_cast<unsigned char>(ch)};
  return is_identifier_char(ch) || std::isspace(uch) || uch == ',';
}

bool is_numeric_char(char ch) {
  auto uch {static_cast<unsigned char>(ch)};
  return std::isdigit(uch) || uch == '.';
}

std::vector<std::string> parse_identifiers(std::string_view sv) {
  if (sv.empty()) {
    return {};
  }

  if (sv.front() != '(' || sv.back() != ')') {
    throw ParseError {errors::ErrInfo {
      .msg {
        std::string {"Error parsing parameters: missing outer parentheses! "}
        + "Input: \x1b[31m" + std::string {sv} + "\x1b[0m"
      },
    }};
  }

  sv = {sv.begin() + 1, sv.end() - 1};
  bool invalid_chars {!std::all_of(sv.begin(), sv.end(), parse::is_signature_char)};

  if (invalid_chars) {
    throw ParseError {errors::ErrInfo {
      .msg {
        std::string {"Error parsing identifiers: contains invalid chars! "}
        + "Input: \x1b[31m" + std::string {sv} + "\x1b[0m"
      },
    }};
  }

  return util::string::parse_list(sv, identifier_len, parse::is_identifier_char);
}

std::vector<std::string> parse_params(std::string_view sv, bool variadic) {
  if (sv.empty()) {
    return {};
  }

  if (sv.front() != '(' || sv.back() != ')') {
    throw ParseError {errors::ErrInfo {
      .msg {
        std::string {"Error parsing parameters: missing outer parentheses! "}
        + "Input: \x1b[31m" + std::string {sv} + "\x1b[0m"
      },
    }};
  }

  sv = {sv.begin() + 1, sv.end() - 1};
  return util::string::parse_list(
    sv,
    [variadic](std::string_view sv) {
      return param_len(sv, variadic);
    },
    [](auto ch) {
      return parse::is_identifier_char(ch) || parse::is_numeric_char(ch)
        || ch == types::str_delim;
    }
  );
}

std::pair<std::size_t, std::size_t> vararg_len(std::string_view sv) {
  if (!sv.starts_with(parse::keywords::vararg)) {
    return {0, 0};
  }

  std::size_t len {parse::keywords::vararg.size()};
  if (sv[len++] != '[') {
    throw ParseError {
      errors::ErrInfo {.msg {"Error parsing vararg-indexing parameter: Missing '['!"}}
    };
  }

  std::string_view idx_sv {sv.begin() + len, sv.end()};
  std::size_t idx_len {number_len(idx_sv)};

  if (!idx_len) {
    throw ParseError {
      errors::ErrInfo {.msg {"Error parsing vararg-indexing parameter: Missing index!"}}
    };
  }

  if (std::any_of(idx_sv.begin(), idx_sv.begin() + idx_len, [](auto ch) {
        return ch == '.';
      })) {
    throw ParseError {errors::ErrInfo {
      .msg {"Error parsing vararg-indexing parameter: Index can't be a float!"}
    }};
  }

  std::size_t parsed_idx {};
  auto [ptr, ec] =
    std::from_chars(sv.begin() + len, sv.begin() + len + idx_len, parsed_idx);

  if (ec != std::errc {} || ptr != sv.data() + len + idx_len) {
    throw ParseError {errors::ErrInfo {
      .msg {"Error parsing vararg-indexing parameter: Index can't be a float!"}
    }};
  }

  len += idx_len;
  if (sv[len++] != ']') {
    throw ParseError {
      errors::ErrInfo {.msg {"Error parsing vararg-indexing parameter: Missing '['!"}}
    };
  }

  return {len, parsed_idx};
}

std::pair<std::string, std::string> parse_assignment(const std::string& s) {
  auto pos {util::string::find_not_quoted(keywords::assignment, s)};
  if (pos == std::string::npos) {
    throw ParseError {errors::ErrInfo {
      .msg = {std::format(
        "Operating on input: \"{}\"\n"
        "Error parsing assignment: not an assignment!",
        s
      )},
    }};
  }

  auto dt_pos {static_cast<std::string::difference_type>(pos)};
  std::string lhs {std::string {s.begin(), s.begin() + dt_pos}};
  std::string rhs {std::string {s.begin() + dt_pos + 1, s.end()}};

  if (rhs.find(keywords::assignment) != std::string::npos) {
    throw ParseError {errors::ErrInfo {
      .msg = {"Error parsing assignment: multi-assignments not allowed!"},
    }};
  }

  util::string::trim(lhs);
  util::string::trim(rhs);

  return {lhs, rhs};
}

std::string substitute(
  std::string_view haystack,
  const std::unordered_map<std::string, std::string>& vars
) {
  std::string substituted;
  bool escaped {false};
  bool in_str {false};

  for (std::size_t i {0}; i < haystack.size(); ++i) {
    if (escaped) {
      substituted += haystack[i];
      escaped = false;
      continue;
    }

    if (!escaped && haystack[i] == types::str_delim) {
      in_str = !in_str;
      continue;
    }

    if (in_str || !is_identifier_char(haystack[i])) {
      substituted += haystack[i];
      continue;
    }

    std::string identifier {haystack[i]};
    std::size_t identifier_idx {i + 1};

    while (
      identifier_idx < haystack.size() && is_identifier_char(haystack[identifier_idx])
    ) {
      identifier.push_back(haystack[identifier_idx]);
      ++identifier_idx;
    }

    auto it {vars.find(identifier)};
    if (it == vars.end()) {
      throw ParseError {errors::ErrInfo {.msg {
        std::format(
          "Error while parsing: use of undefined identifier '{}'",
          identifier
        ),
      }}};
    }

    substituted += it->second;

    if (identifier_idx >= haystack.size()) {
      return substituted;
    } 

    i = identifier_idx - 1;
  }

  return substituted;
}

std::string interpolate(
  std::string_view haystack,
  const std::unordered_map<std::string, std::string>& vars,
  char left_delim,
  char right_delim
) {
  std::string interpolated;
  bool escaped {false};

  for (std::size_t i {0}; i < haystack.size(); ++i) {
    if (escaped) {
      interpolated += haystack[i];
      escaped = false;
      continue;
    }

    if (haystack[i] == '\\') {
      escaped = true;
      continue;
    }

    if (haystack[i] != left_delim) {
      interpolated += haystack[i];
      continue;
    }

    auto it {std::find(
      haystack.begin() + static_cast<std::string::difference_type>(i),
      haystack.end(),
      right_delim
    )};

    if (it == haystack.end()) {
      throw ParseError {errors::ErrInfo {.msg {
        std::format("Error interpolating string: Missing closing '{}'!", right_delim)
      }}};
    }

    std::string identifier {
      haystack.begin() + static_cast<std::string::difference_type>(i) + 1,
      it
    };

    auto var {vars.find(identifier)};
    if (var == vars.end()) {
      throw ParseError {errors::ErrInfo {.msg {std::format(
        "Error interpolating string: can't insert undefined variable \"{}\"",
        identifier
      )}}};
    }

    i += identifier.size() + 1;
    interpolated += var->second;
  }

  return interpolated;
}

std::pair<std::size_t, std::size_t> enclosed_area(
  std::string_view haystack,
  char left_delim,
  char right_delim
) {
  std::size_t left_pos {
    util::string::find_not_quoted(std::string {left_delim}, haystack)
  };

  if (left_pos == std::string::npos) {
    return {std::string::npos, std::string::npos};
  }

  std::size_t level {1};
  bool in_str {false};
  bool escaped {false};

  for (std::size_t i {left_pos + 1}; i < haystack.size(); ++i) {
    if (haystack[i] == '\\') {
      escaped = !escaped;
      continue;
    }

    if (!escaped && haystack[i] == types::str_delim) {
      in_str = !in_str;
      continue;
    }

    if (escaped) {
      escaped = false;
      continue;
    }

    if (!in_str && haystack[i] == left_delim) {
      ++level;
    }

    if (haystack[i] != right_delim) {
      continue;
    }

    if (level <= 1) {
      return {left_pos + 1, i};
    }

    --level;
  }

  return {left_pos + 1, std::string::npos};
}
} // namespace worm::parse
