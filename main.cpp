#include <algorithm>
#include <iostream>
#include <filesystem>
#include <vector>
#include <cstdlib>
#include <system_error>

#include "scanner.hpp"
#include "searcher.hpp"

namespace fs = std::filesystem;

static void check_user_syntax_error(const int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Wrong syntax used, please refer to the following\n"
        << "Usage: " << argv[0] << " <folder path>\n";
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
        for (const auto &entry : items.unreadable_directories)
        {
            std::cerr << entry.string() << '\n';
        }
    }
}

int main(const int argc, char* argv[])
{
    check_user_syntax_error(argc, argv);

    const fs::path target_directory = argv[1];
    std::error_code ec;

    scanned_items items = scan_directory(target_directory, ec);

    if (ec)
    {
        std::cerr << "Cannot scan: " << target_directory.string() << '\n' << ec.message() << '\n';
        return 1;
    }

    std::ranges::sort(items.files);
    std::ranges::sort(items.unreadable_directories);

    print_printables(items);

    const std::vector<search_match> matches = find_matches("/home/omkar/projects/filescout/scanner.hpp", "scan", ec);

    if (ec)
    {
        std::cerr << ec.message() << '\n';
        return 1;
    }

    for (const auto& match : matches)
    {
        std::cout << match.file_path.string() << ":" << match.line_number << ":" << match.matched_line << '\n';
    }

    return 0;
}
