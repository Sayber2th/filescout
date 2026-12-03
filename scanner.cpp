#include <system_error>
#include <filesystem>

#include "scanner.hpp"

namespace fs = std::filesystem;

static void validate_directory(const fs::path& target_directory, std::error_code& ec)
{
    ec.clear();

    const bool is_dir = fs::is_directory(target_directory, ec);
    if (!is_dir && !ec)
    {
        ec = std::make_error_code(std::errc::not_a_directory);
    }
}

static void custom_recursive_directory_iterator(const fs::path& folder_path, scanned_items& items)
{
    std::error_code ec;
    fs::directory_iterator iterator(folder_path, ec);
    if (ec)
    {
        items.unreadable_directories.push_back(folder_path);
        return;
    }

    for (; iterator != fs::directory_iterator(); iterator.increment(ec))
    {
        const auto& entry = *iterator;
        std::error_code loop_ec;

        const fs::file_status status = entry.symlink_status(loop_ec);
        if (loop_ec)
        {
            items.unidentifiable_entries.push_back(entry.path());
            continue;
        }

        if (fs::is_symlink(status))
        {
            continue;
        }
        if (fs::is_regular_file(status))
        {
            items.files.push_back(entry);
        }
        else if (fs::is_directory(status))
        {
            custom_recursive_directory_iterator(entry.path(), items);
        }
    }

    if (ec)
    {
        items.unreadable_directories.push_back(folder_path);
    }
}

scanned_items scan_directory(const fs::path& target_directory, std::error_code& ec)
{
    scanned_items items;
    validate_directory(target_directory, ec);
    if (ec)
    {
        return items;
    }

    custom_recursive_directory_iterator(target_directory, items);

    return items;
}
