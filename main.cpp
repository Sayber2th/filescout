#include <algorithm>
#include <iostream>
#include <filesystem>
#include <vector>
#include <cstdlib>
#include <system_error>
#include <string_view>

#include "scanner.hpp"
#include "searcher.hpp"

namespace fs = std::filesystem;

enum class path_type
{
    file, directory,
    other, //
    unknown // Type could not be determined
};

constexpr int exit_match_or_ok = 0;
constexpr int exit_no_match = 1;
constexpr int exit_error = 2;


static void print_usage(char* argv[])
{
    std::cerr << "Please refer to the following command formats:\n"
    << "To scan: " << argv[0] << " scan <folder>\n"
    << "To search a specific file: " << argv[0] << " search <file path> <search query>\n"
    << "To search all files within a directory: " << argv[0] << " search <directory> <search query>\n";
}

static void check_user_syntax_error(const int argc, char* argv[])
{
    if (!argv[1])
    {
        print_usage(argv);
        std::exit(exit_error);
    }

    if (std::string_view(argv[1]) != "scan" && std::string_view(argv[1]) != "search")
    {
        std::cerr << "Unidentified command used.\n";
        print_usage(argv);
        std::exit(exit_error);
    }

    if ((std::string_view(argv[1]) == "scan" && argc != 3) || (std::string_view(argv[1]) == "search" && argc != 4))
    {
        std::cerr << "Wrong number of arguments provided.\n";
        print_usage(argv);
        std::exit(exit_error);
    }
}

static void print_scan_failures(const scanned_items& items)
{
    if (!items.unreadable_directories.empty())
    {
        std::cerr << "The following directories are not readable:\n";
        for (const auto& entry : items.unreadable_directories)
        {
            std::cerr << entry.string() << '\n';
        }
    }
    if (!items.unidentifiable_entries.empty())
    {
        std::cerr << "The following entries failed:\n";
        for (const auto& entry : items.unidentifiable_entries)
        {
            std::cerr << entry.string() << '\n';
        }
    }
}

static void print_scan_printables(const scanned_items& items)
{
    if (!items.files.empty())
    {
        for (const auto& entry : items.files)
        {
            std::cout << entry.string() << '\n';
        }
    }

    print_scan_failures(items);
}

static void print_matches(const std::vector<search_match>& matches)
{
    for (const auto& match : matches)
    {
        std::cout << match.file_path.string() << ":" << match.line_number << ":" << match.matched_line << '\n';
    }
}

static void print_search_fails(const std::vector<search_fail>& failed_files)
{
    if (!failed_files.empty())
    {
        std::cerr << "Failed to search the following files:\n";
        for (const auto&[file_path, reason_ec] : failed_files)
        {
            std::cerr << file_path.string() << " : " << reason_ec.message() << '\n';
        }
    }
}

static void print_skipped_files(const std::vector<fs::path>& unsupported_files)
{
    if (!unsupported_files.empty())
    {
        std::cerr << "The following files are unsupported (binary or non-text encoding) and skipped:\n";
        for (const auto& file_path : unsupported_files)
        {
            std::cerr << file_path.string() << '\n';
        }
    }
}

[[nodiscard]] static path_type determine_path_type(const fs::path& path, std::error_code& ec)
{
    path_type type;
    ec.clear();
    const fs::file_status status = fs::status(path, ec);

    if (ec)
    {
        type = path_type::unknown;
        return type;
    }
    if (fs::is_regular_file(status))
    {
        type = path_type::file;
    }
    else if (fs::is_directory(status))
    {
        type = path_type::directory;
    }
    else
    {
        type = path_type::other;
    }

    return type;
}

int main(const int argc, char* argv[])
{
    check_user_syntax_error(argc, argv);

    const auto command = std::string_view(argv[1]);
    const fs::path target_path = argv[2];
    std::error_code ec;

    /*Scan logic*/
    if (command == "scan")
    {
        scanned_items items = scan_directory(target_path, ec);

        if (ec)
        {
            std::cerr << "Cannot scan: " << target_path.string() << '\n' << ec.message() << '\n';
            return exit_error;
        }

        std::ranges::sort(items.files);
        std::ranges::sort(items.unreadable_directories);
        std::ranges::sort(items.unidentifiable_entries);

        print_scan_printables(items);

        if (!items.unreadable_directories.empty() || !items.unidentifiable_entries.empty())
        {
            return exit_error;
        }
    }

    /*Search logic*/
    else if (command == "search")
    {
        const std::string search_query = std::string(argv[3]);
        if (search_query.empty())
        {
            std::cerr << "No search query provided.\n";
            print_usage(argv);
            return exit_error;
        }

        switch (determine_path_type(target_path, ec))
        {
            case path_type::file:
            {
                bool is_unsupported_file = false;
                const std::vector<search_match> matches = find_matches(target_path, search_query, is_unsupported_file, ec);

                if (ec)
                {
                    std::cerr << "Cannot search: " << target_path.string() << '\n' << ec.message() << '\n';
                    if (!matches.empty())
                    {
                        std::cerr << "File partially searched with following matches:\n";
                        print_matches(matches);
                    }
                    return exit_error;
                }

                if (!matches.empty())
                {
                    print_matches(matches);
                    return exit_match_or_ok;
                }

                if (is_unsupported_file)
                {
                    std::cerr << "The specified file is unsupported (binary or non-text encoding) and was skipped.\n";
                }

                return exit_no_match;
            }

            case path_type::directory:
            {
                scanned_items items = scan_directory(target_path, ec);

                if (ec)
                {
                    std::cerr << "Cannot scan: " << target_path.string() << '\n' << ec.message() << '\n';
                    return exit_error;
                }

                std::ranges::sort(items.files);
                std::ranges::sort(items.unreadable_directories);
                std::ranges::sort(items.unidentifiable_entries);

                auto [matches, failed_files, unsupported_files, did_single_threaded_fallback] = search_files(items.files, search_query, ec);

                if (ec)
                {
                    std::cerr << "Cannot search: " << target_path.string() << '\n' << ec.message() << '\n';
                    return exit_error;
                }

                if (did_single_threaded_fallback)
                {
                    std::cerr << "File search had to fall back to single threaded search\n";
                }

                print_matches(matches);
                print_skipped_files(unsupported_files);
                if (!items.unreadable_directories.empty() || !items.unidentifiable_entries.empty() || !failed_files.empty())
                {
                    print_scan_failures(items);
                    print_search_fails(failed_files);
                    return exit_error;
                }
                if (matches.empty())
                {
                    return exit_no_match;
                }
                return exit_match_or_ok;
            }

            // Unidentifiable path type
            case path_type::other:
            {
                std::cerr << "The specified path cannot be searched:\n"
                << target_path.string() << '\n';
                return exit_error;
            }

            // Path type check failed
            case path_type::unknown:
            {
                std::cerr << "Failed to check the path:\n"
                << target_path.string() << '\n' << ec.message() << '\n';
                return exit_error;
            }
        }
    }

    return exit_match_or_ok;
}
