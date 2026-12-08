#include "file_storage.hpp"

#include <share.h>
#include <stdio.h>

bool FileStorage::lockFile(const std::filesystem::path& path) {
    lock_.reset(_wfsopen(path.c_str(), L"ab", _SH_DENYRW));
    return static_cast<bool>(lock_);
}
