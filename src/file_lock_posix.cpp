#include "file_storage.hpp"

#include <stdio.h>
#include <sys/file.h>

bool FileStorage::lockFile(const std::filesystem::path& path) {
    lock_.reset(std::fopen(path.c_str(), "ab"));
    return lock_ && flock(fileno(lock_.get()), LOCK_EX | LOCK_NB) == 0;
}
