#include "worm/parse/types.h"

#include <algorithm>
#include <cctype>
#include <string_view>

namespace worm::parse::types {
bool is_int(std::string_view sv) {
  if (sv.empty()) {
    return false;
  }

  if (sv[0] == '-' && sv.size() == 1) {
    return false;
  }

  return (sv[0] == '-' || std::isdigit(sv[0]))
    && std::all_of(sv.begin() + 1, sv.end(), [](auto ch) {
         return std::isdigit(ch);
       });
}
} // namespace worm::parse::types
