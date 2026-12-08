#ifndef WORM_PARSE_KEYWORDS_H
#define WORM_PARSE_KEYWORDS_H

#include <string_view>

namespace worm::parse::keywords {
inline constexpr std::string_view func_decl {"func"};
inline constexpr std::string_view condition {"if"};
/* It must hold that `is_identifier_char(vararg[0]) == true` */
inline constexpr std::string_view vararg {"vararg"};
inline constexpr std::string_view assignment {"="};
inline constexpr std::string_view comment {"#"};

/* 
 * Suffixes used in the configuration files to (dis)allow
 * either a script or a shell command pattern from being executed
 */
inline constexpr std::string_view cfg_script {"SCRIPT:"};
inline constexpr std::string_view cfg_pattern {"PATTERN:"};

inline constexpr std::string_view addition {"+"};
inline constexpr std::string_view subtraction {"-"};
inline constexpr std::string_view multiplication {"*"};
inline constexpr std::string_view equality {"=="};
inline constexpr std::string_view logical_and {"&&"};
inline constexpr std::string_view logical_or {"||"};
inline constexpr std::string_view logical_xor {"^"};

inline constexpr std::string_view true_constant {"true"};
inline constexpr std::string_view false_constant {"false"};
} // namespace worm::parse::keywords

#endif // WORM_PARSE_KEYWORDS_H
