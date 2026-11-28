#ifndef FILESCOUT_SEARCHER_HPP
#define FILESCOUT_SEARCHER_HPP

#include <filesystem>
#include <string>
#include <vector>
#include <system_error>
#include <cstddef>

struct search_match
{
    std::filesystem::path file_path;
    std::size_t line_number = 0; //counting from 1
    std::size_t first_match_byte_offset = 0; //counting from 0
    std::string matched_line;
};

// If reading a file fails halfway, the function stops, sets the error code 'ec' and returns a partial list of matches found.
// An empty search string is an invalid argument: ec is set and the returned list is empty.
// Callers must check ec even when the returned list is non-empty.
// One trailing '\r' is removed from each line.
[[nodiscard]] std::vector<search_match> find_matches(
    const std::filesystem::path& file_path,
    const std::string& search_string,
    std::error_code& ec);

#endif //FILESCOUT_SEARCHER_HPP
