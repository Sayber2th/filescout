#include <algorithm>
#include <iostream>
#include <filesystem>
#include <vector>
#include <cstdlib>
#include <system_error>
#include <string_view>

#include "scanner.hpp"

namespace fs = std::filesystem;

static void check_user_syntax_error(const int argc, char* argv[])
{
    if (argc != 3 || std::string_view(argv[1]) != "scan")
    {
        std::cerr << "Wrong syntax used, please refer to the following\n"
        << "Usage: " << argv[0] << " scan <folder>\n";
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

    const fs::path target_directory = argv[2];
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

    return 0;
}
