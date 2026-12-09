#ifndef WORM_PARSE_TYPES_H
#define WORM_PARSE_TYPES_H

#include <string_view>

namespace worm::parse::types {
/* char value that .worm source code should use to wrap strings in */
inline constexpr char str_delim {'"'};
inline constexpr char shell_cmd_delim {'`'};
[[nodiscard]] bool is_int(std::string_view);
} // namespace worm::parse::types

#endif // WORM_PARSE_TYPES_H
