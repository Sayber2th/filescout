#include <fstream>
#include <system_error>
#include <cerrno>

#include "searcher.hpp"

std::vector<search_match> find_matches(const std::filesystem::path& file_path, const std::string& search_string, std::error_code& ec)
{
    ec.clear();

    std::vector<search_match> matches;
    std::string line;
    std::size_t line_number = 0;

    if (search_string.empty())
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return matches;
    }

    errno = 0;
    std::ifstream file(file_path);

    if (!file.is_open())
    {
        const int reason = errno;
        ec.assign(reason != 0 ? reason : EIO, std::generic_category());
        return matches;
    }

    errno = 0;
    while (std::getline(file, line))
    {
        line_number ++;

        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        std::size_t byte_offset = line.find(search_string);
        if (byte_offset != std::string::npos)
        {
            search_match match;
            match.first_match_byte_offset = byte_offset;
            match.line_number = line_number;
            match.matched_line = line;
            match.file_path = file_path;
            matches.push_back(std::move(match));
        }
        errno = 0; //every successful loop iteration resets the errno so only a failure sets it and is the latest record on errno
    }

    if (file.bad())
    {
        const int reason = errno;
        ec.assign(reason != 0 ? reason : EIO, std::generic_category());
        return matches;
    }

    return matches;
}

search_results search_files(const std::vector<std::filesystem::path> &file_paths, const std::string &search_query,
    std::error_code &ec)
{
    search_results results;

    ec.clear();
    if (search_query.empty())
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return results;
    }

    for (const auto& file_path : file_paths)
    {
        std::error_code file_ec;
        std::vector<search_match> matches = find_matches(file_path, search_query, file_ec);

        for (auto& match : matches)
        {
            results.matches.push_back(std::move(match));
        }

        if (file_ec)
        {
            results.failed_files.push_back(search_fail(file_path, file_ec));
        }
    }

    return results;
}
