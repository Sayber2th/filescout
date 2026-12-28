#include "searcher.hpp"

#include <fstream>
#include <system_error>
#include <cerrno>
#include <array>
#include <algorithm>
#include <ios>
#include <utility>
#include <atomic>
#include <mutex>
#include <functional>
#include <thread>
#include <tuple>

constexpr std::size_t unsupported_file_sample_size = 4096;

std::vector<search_match> find_matches(const std::filesystem::path& file_path, const std::string& search_string,
    bool& skipped_unsupported_file, std::error_code& ec)
{
    ec.clear();
    skipped_unsupported_file = false;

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
    std::array<char, unsupported_file_sample_size> buffer;
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    const std::streamsize bytes_read = file.gcount();

    if (file.bad())
    {
        const int reason = errno;
        ec.assign(reason != 0 ? reason : EIO, std::generic_category());
        return matches;
    }

    // Binary detection is a heuristic: only the first 4096 bytes are sampled, so a NUL byte further in goes
    // unnoticed and the file is searched as text. UTF-16 and UTF-32 text contains NUL bytes for ordinary
    // characters, so those files are skipped too; searching them would need decoding.

    const auto sample_end = buffer.begin() + bytes_read;
    if (std::find(buffer.begin(), sample_end, '\0') != sample_end)
    {
        skipped_unsupported_file = true;
        return matches;
    }

    file.clear();
    errno = 0;
    file.seekg(0);
    if (file.fail())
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

static void search_multiple_files(
    const std::vector<std::filesystem::path>& file_paths,
    const std::string &search_query,
    search_results& results,
    std::atomic<size_t>& file_paths_index,
    std::mutex& search_mutex)
{
    while (true)
    {
        const std::size_t local_file_paths_index = file_paths_index++;
        if (local_file_paths_index >= file_paths.size()) break; // Break the loop if all files have been processed

        const std::filesystem::path& file_path = file_paths.at(local_file_paths_index);
        bool is_unsupported_file = false;
        std::error_code file_ec;
        std::vector<search_match> matches = find_matches(file_path, search_query, is_unsupported_file, file_ec);

        std::lock_guard<std::mutex> search_lock(search_mutex);
        for (auto& match : matches)
        {
            results.matches.push_back(std::move(match));
        }

        if (is_unsupported_file)
        {
            results.unsupported_files.push_back(file_path);
        }

        if (file_ec)
        {
            results.failed_files.push_back(search_fail(file_path, file_ec));
        }
    }
}

static void sort_results(search_results& results)
{
    std::ranges::sort(results.matches,
        {},
        [](const search_match& match) { return std::tie(match.file_path, match.line_number); });

    std::ranges::sort(results.failed_files, {}, &search_fail::file_path);
    std::ranges::sort(results.unsupported_files);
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

    const unsigned int reported = std::thread::hardware_concurrency();
    const unsigned int thread_count = reported == 0 ?  1 : reported;

    std::atomic<size_t> file_paths_index = 0;
    std::vector<std::thread> workers;
    std::mutex search_mutex;

    try
    {
        for (unsigned int i = 0; i < thread_count; i++)
        {
            workers.emplace_back(search_multiple_files,
                std::cref(file_paths),
                std::cref(search_query),
                std::ref(results),
                std::ref(file_paths_index),
                std::ref(search_mutex));
        }
    }
    catch (const std::system_error&) // Starting a thread failed at some point
    {
        if (workers.empty())
        {
            search_multiple_files(file_paths, search_query, results, file_paths_index, search_mutex);
            results.did_single_threaded_fallback = true;
        }
    }

    for (std::thread& worker : workers)
    {
        worker.join();
    }

    sort_results(results);

    return results;
}
