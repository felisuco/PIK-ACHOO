#ifndef PIKA_CONFIG_FILE_HPP
#define PIKA_CONFIG_FILE_HPP

#include <string>
#include <string_view>
#include <vector>

namespace pika {

/** One "name = value" line of a config file */
struct ConfigEntry {
  std::string name;
  std::string value;
  int line {0};  // Line number in the file (from 1), for the error messages

  bool operator==(const ConfigEntry&) const = default;
};

/** The entries of a config file, and the lines that couldn't be read */
struct ConfigFile {
  std::vector<ConfigEntry> entries;
  // One message per bad line ("line 3: ..."). The rest of the file is still read.
  std::vector<std::string> errors;
};

namespace detail {

/** @return The text without the spaces and tabs at both ends */
inline std::string_view trim(std::string_view text) {
  constexpr std::string_view blanks {" \t\r"};
  const auto first = text.find_first_not_of(blanks);
  if (first == std::string_view::npos) {
    return {};
  }
  const auto last = text.find_last_not_of(blanks);
  return text.substr(first, last - first + 1);
}

} // namespace detail

/**
 * Read a simple config file: one "name = value" per line. Blank lines and lines starting with '#' or ';'
 * are ignored, and the spaces around the name and the value too (the value can have spaces inside it, as in
 * "Keypad Enter"). It never fails: a bad line is reported in the errors and skipped.
 * @param text The contents of the file (LF or CRLF line ends)
 * @return The entries, in file order, and the errors
 */
inline ConfigFile parse_config(const std::string_view text) {
  ConfigFile config;
  int line_number = 0;
  std::size_t start = 0;
  while (start <= text.size()) {
    const auto end = text.find('\n', start);
    const auto raw = text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
    start = (end == std::string_view::npos) ? text.size() + 1 : end + 1;
    ++line_number;

    const std::string_view line = detail::trim(raw);
    if (line.empty() || line.front() == '#' || line.front() == ';') {
      continue;
    }
    const auto equals = line.find('=');
    if (equals == std::string_view::npos) {
      config.errors.push_back("line " + std::to_string(line_number) + ": expected 'name = value'");
      continue;
    }
    const std::string_view name = detail::trim(line.substr(0, equals));
    const std::string_view value = detail::trim(line.substr(equals + 1));
    if (name.empty()) {
      config.errors.push_back("line " + std::to_string(line_number) + ": missing the name before '='");
      continue;
    }
    config.entries.push_back({std::string(name), std::string(value), line_number});
  }
  return config;
}

} // namespace pika

#endif // PIKA_CONFIG_FILE_HPP
