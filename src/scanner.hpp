#ifndef FILESCOUT_SCANNER_HPP
#define FILESCOUT_SCANNER_HPP

#include <vector>
#include <filesystem>
#include <system_error>

struct scanned_items
{
    std::vector<std::filesystem::path> files; //regular files only
    std::vector<std::filesystem::path> unreadable_directories; //could not be opened or iterated
    std::vector<std::filesystem::path> unidentifiable_entries; //entry type could not be determined
};

// Recursively collects the regular files under 'target_directory'. Results are not sorted.
// 'ec' is set only when the start path itself is invalid (for example it doesn't exist or isn't a directory),
// and the returned items are then empty. A start path that is a symlink to a directory is accepted.
// Problems inside the tree do not set 'ec'; they are reported in the returned items instead:
//  - unreadable_directories: directories that couldn't be opened, or whose listing failed partway.
//    Files found in such a directory before the failure are still in 'files'.
//  - unidentifiable_entries: entries whose type couldn't be determined.
// Symlinks inside the tree are not followed or listed, which also avoids symlink loops.
// Other entry types (sockets, FIFOs, device files) are ignored.
// A clear 'ec' doesn't mean the whole tree was scanned, so callers must also check unreadable_directories
// and unidentifiable_entries.
[[nodiscard]] scanned_items scan_directory(const std::filesystem::path& target_directory, std::error_code& ec);

#endif //FILESCOUT_SCANNER_HPP
