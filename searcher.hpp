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
    std::vector<std::filesystem::path> unsupported_files; //NUL byte in the first 4096 bytes (binary, UTF-16 or UTF-32)
    bool did_single_threaded_fallback = false; // Did search_files fall back to single threaded search
};

// Searches one file and returns the first match on each line. One trailing '\r' is removed from each line.
// If the file is skipped as unsupported (see below), 'skipped_unsupported_file' is true, the returned list is
// empty and 'ec' is clear. This is not an error.
// If reading fails halfway, the function stops, sets 'ec' and returns the matches found so far.
// An empty search string is an invalid argument: 'ec' is set and the returned list is empty.
// Callers must check both 'ec' and 'skipped_unsupported_file', whether or not the returned list is empty.
// A file is unsupported when a NUL byte appears in its first 4096 bytes.
[[nodiscard]] std::vector<search_match> find_matches(
    const std::filesystem::path& file_path,
    const std::string& search_string,
    bool& skipped_unsupported_file,
    std::error_code& ec);

// Searches each file in the list for the query.
// results.matches is sorted by file path in ascending order, then by the entry line number.
// results.unsupported_files and results.failed_files are sorted only by file path.
// An empty query sets 'ec' to invalid_argument and returns empty results without opening any file.
// Failures on individual files do not set 'ec'. A file that can't be opened or fully read goes into
// failed_files with its error code, and the search continues. Matches found before a read failure are kept,
// so a file can appear in both matches and failed_files.
// A file skipped as unsupported (see find_matches) goes into unsupported_files, not failed_files.
// A clear 'ec' doesn't mean every file was searched, so callers must also check failed_files and unsupported_files.
// If no thread was started, it falls back to single threaded search and sets 'did_single_threaded_fallback' to true,
// and callers can check that variable for additional information.
[[nodiscard]] search_results search_files(
    const std::vector<std::filesystem::path>& file_paths,
    const std::string& search_query,
    std::error_code& ec);

#endif //FILESCOUT_SEARCHER_HPP
