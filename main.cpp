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

static void print_usage(char* argv[])
{
    std::cerr << "Please refer to the following command formats:\n"
    << "To scan: " << argv[0] << " scan <folder>\n"
    << "To search: " << argv[0] << " search <file path> <search query>\n";
}

static void check_user_syntax_error(const int argc, char* argv[])
{
    if (!argv[1])
    {
        print_usage(argv);
        std::exit(1);
    }

    if (std::string_view(argv[1]) != "scan" && std::string_view(argv[1]) != "search")
    {
        std::cerr << "Unidentified command used.\n";
        print_usage(argv);
        std::exit(1);
    }

    if ((std::string_view(argv[1]) == "scan" && argc != 3) || (std::string_view(argv[1]) == "search" && argc != 4))
    {
        std::cerr << "Wrong number of arguments provided.\n";
        print_usage(argv);
        std::exit(1);
    }
}

static void print_printables(const scanned_items& items)
{
    if (!items.files.empty())
    {
        for (const auto& entry : items.files)
        {
            std::cout << entry.string() << '\n';
        }
    }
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

int main(const int argc, char* argv[])
{
    check_user_syntax_error(argc, argv);

    std::error_code ec;

    /*Scan logic*/
    if (std::string_view(argv[1]) == "scan")
    {
        const fs::path target_directory = argv[2];
        scanned_items items = scan_directory(target_directory, ec);

        if (ec)
        {
            std::cerr << "Cannot scan: " << target_directory.string() << '\n' << ec.message() << '\n';
            return 1;
        }

        std::ranges::sort(items.files);
        std::ranges::sort(items.unreadable_directories);
        std::ranges::sort(items.unidentifiable_entries);

        print_printables(items);
    }

    /*Search logic*/
    else if (std::string_view(argv[1]) == "search")
    {
        if (std::string_view(argv[3]).empty())
        {
            std::cerr << "No search query provided.\n";
            print_usage(argv);
            return 1;
        }

        const std::vector<search_match> matches = find_matches(argv[2], argv[3], ec);

        if (ec)
        {
            std::cerr << "Cannot search: " << std::string(std::string_view(argv[2])) << '\n' << ec.message() << '\n';
            return 1;
        }

        for (const auto& match : matches)
        {
            std::cout << match.file_path.string() << ":" << match.line_number << ":" << match.matched_line << '\n';
        }
    }

    return 0;
}
