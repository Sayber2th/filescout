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

struct search_fail
{
    std::filesystem::path file_path;
    std::error_code reason_ec;
};

struct search_results
{
    std::vector<search_match> matches;
    std::vector<search_fail> failed_files;
};

// If reading a file fails halfway, the function stops, sets the error code 'ec' and returns a partial list of matches found.
// An empty search string is an invalid argument: ec is set and the returned list is empty.
// Callers must check ec even when the returned list is non-empty.
// One trailing '\r' is removed from each line.
[[nodiscard]] std::vector<search_match> find_matches(
    const std::filesystem::path& file_path,
    const std::string& search_string,
    std::error_code& ec);

// Searches each file in the given list for the query.
// Results follow the order of the list and are not sorted internally.
// An empty query sets ec to invalid_argument and returns empty results without opening any file.
// A failure on an individual file does not set ec.
// A file that can't be opened or fully read is added to failed_files with its path and error code and the search
// continues through the rest of the files.
// Matches found before a read failure are kept, so a file can appear in both matches and failed_files.
// A clear ec doesn't mean every file was searched, so callers must also check failed_files.
[[nodiscard]] search_results search_files(
    const std::vector<std::filesystem::path>& file_paths,
    const std::string& search_query,
    std::error_code& ec);

#endif //FILESCOUT_SEARCHER_HPP
