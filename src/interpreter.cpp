#include "worm/interpreter.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "worm/errors/err_info.h"
#include "worm/errors/interpreter_error.h"
#include "worm/expression/expression.h"
#include "worm/functions/functions.h"
#include "worm/parse/construct.h"
#include "worm/parse/keywords.h"
#include "worm/parse/parse.h"
#include "worm/parse/types.h"
#include "worm/shell/shell.h"
#include "worm/util/filesystem.h"
#include "worm/util/string.h"

namespace worm {
namespace {
constexpr std::string cfg_dir {"~/.config/worm/"};

std::vector<std::string>::const_iterator param_for_arg(
  const std::string& arg,
  const std::vector<std::string>& argv
) {
  auto it {std::find(argv.begin(), argv.end(), arg)};
  if (it != argv.end()) {
    return ++it;
  } else {
    return it;
  }
}

std::ifstream& nextline_check_indent(
  std::ifstream& file,
  std::string& buf,
  std::size_t& indent_lvl,
  const std::size_t indent_width
) {
  std::getline(file, buf);

  std::size_t comment_pos =
    util::string::find_not_quoted(parse::keywords::comment, buf);
  if (comment_pos != std::string::npos) {
    buf.erase(comment_pos);
    while (!buf.empty() && util::string::isspace(buf.back())) {
      buf.pop_back();
    }
  }

  indent_lvl = util::string::indent_lvl(buf);

  if (indent_lvl == buf.size()) {
    buf.clear();
    indent_lvl = 0;
  }

  if (indent_lvl % indent_width) {
    throw std::invalid_argument("Error reading .worm source code: sloppy indentation!");
  }

  return file;
}
} // namespace

Interpreter::Interpreter(const std::vector<std::string>& args)
    : args {args}
    , xtrace {std::find(args.begin(), args.end(), "--xtrace") != args.end()} {
  if (args.size() < 2 || !args[1].ends_with(".worm")) {
    throw std::invalid_argument(
      "Error initalizing interpreter: No .worm file to execute!"
    );
  }

  /*
   * This is the place to add command-line argument validation or implement logic
   * for flags that can be passed to the interpreter
   */

  file = std::ifstream {args[1]};
  if (!file) {
    throw std::runtime_error(
      std::format("Error initializing interpreter: Couldn't open file '{}'!", args[1])
    );
  }

  file_name = std::string {args[1]};

  // Invalid whitelist/blacklist paths are ignored
  std::string whitelist_path {
    util::filesystem::resolve_home(cfg_dir + "whitelist.txt")
  };
  auto wl_it {param_for_arg("--whitelist", args)};

  if (wl_it != args.end() && wl_it->front() != '-') {
    whitelist_path = *wl_it;
  }

  std::string blacklist_path {
    util::filesystem::resolve_home(cfg_dir + "blacklist.txt")
  };
  auto bl_it {param_for_arg("--blacklist", args)};

  if (bl_it != args.end() && bl_it->front() != '-') {
    blacklist_path = *bl_it;
  }

  std::string file_name_head {util::filesystem::head(file_name)};
  shell::populate_blacklist(whitelist_path, file_name_head, false);
  shell::populate_blacklist(blacklist_path, file_name_head, true);
}

/*
 * Currently no checks are performed whether the indentation is exactly valid
 * Only checks whether the indendation is overall valid (divisor of `indent_width`
 * and blocks are considered closed whenever indentation falls back to the block-opening
 * indentation or less
 */
void Interpreter::run() {
  const std::size_t indent_width {2};
  std::size_t indent_lvl {0};
  std::size_t line_pos {0};
  std::size_t line_offset {0};
  std::string line;
  bool reread_line {false};
  std::ifstream::pos_type last_pos {};

  try {
    while (nextline_check_indent(file, line, indent_lvl, indent_width)) {
      if (reread_line) {
        file.clear();
        file.seekg(last_pos);
        nextline_check_indent(file, line, indent_lvl, indent_width);
        reread_line = false;
      } else {
        last_pos = file.tellg();
      }

      ++line_pos;
      line_pos += line_offset;
      line_offset = 0;

      if (line.empty()) {
        continue;
      }

      switch (parse::construct::determine_construct(line)) {
        case parse::construct::Construct::Assignment: {
          auto [lhs, rhs] = parse::parse_assignment(line);
          if (!std::all_of(lhs.begin(), lhs.end(), parse::is_identifier_char)) {
            throw errors::InterpreterError {errors::ErrInfo {
              .msg {"Error for assignment: left hand side contains invalid chars!"}
            }};
          }

          switch (parse::construct::determine_construct(rhs)) {
            case parse::construct::Construct::Expression: {
              rhs = parse::substitute(rhs, vars);
              rhs = expression::evaluate(rhs);
              auto it {vars.find(rhs)};

              if (it != vars.end()) {
                vars[lhs] = it->second;
              } else {
                vars[lhs] = rhs;
              }

              break;
            }
            case parse::construct::Construct::ShellCmd: {
              rhs = util::string::strip_circumfix(rhs, parse::types::shell_cmd_delim);
              rhs = parse::interpolate(rhs, vars);
              vars[lhs] = shell::execute({rhs}, xtrace);
              break;
            }
            default: {
              throw errors::InterpreterError {errors::ErrInfo {
                .msg {std::format(
                  "Not yet implemented: {}",
                  parse::construct::to_string(
                    parse::construct::determine_construct(line)
                  )
                )},
              }};
            }
          }
          break;
        }
        case parse::construct::Construct::FuncDecl: {
          std::vector func_def_lines {line};
          std::size_t base_indent_lvl {indent_lvl};

          while (nextline_check_indent(file, line, indent_lvl, indent_width)) {
            auto cur_indent {util::string::indent_lvl(line)};
            if (!line.empty() && cur_indent <= base_indent_lvl) {
              reread_line = true;
              break;
            }

            ++line_offset;
            func_def_lines.push_back(line);
            last_pos = file.tellg();
          }

          functions::def_func(func_def_lines);
          break;
        }
        case parse::construct::Construct::Statement: {
          functions::substitute_execute(line, vars);
          break;
        }
        default:
          throw errors::InterpreterError {errors::ErrInfo {
            .msg {std::format(
              "Not yet implemented: {}",
              parse::construct::to_string(parse::construct::determine_construct(line))
            )},
          }};
      }
    }
  } catch (const errors::InterpreterError& e) {
    bool debug_mode {std::find(args.begin(), args.end(), "--debug") != args.end()};
    throw errors::InterpreterError {errors::ErrInfo {
      .msg {std::format(
        "in \x1b[4m{}\x1b[0m at line \x1b[1m{}\x1b[0m:",
        file_name,
        line_pos + e.err_info.line_offset
      )},
      .og_err {std::make_exception_ptr(debug_mode ? e : e.shortened())}
    }};
  }
}
} // namespace worm
