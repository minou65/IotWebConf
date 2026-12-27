#pragma once

#include <algorithm>
#include <cstring>
#include <map>
#include <string>

class File {
public:
  File() = default;
  explicit File(std::string* data) : data_(data) {}
  explicit operator bool() const { return data_ != nullptr; }
  size_t size() const { return data_->size(); }
  int read() {
    return position_ < data_->size() ? static_cast<unsigned char>((*data_)[position_++]) : -1;
  }
  size_t readBytes(char* buffer, size_t length) {
    const size_t count = (std::min)(length, data_->size() - position_);
    memcpy(buffer, data_->data() + position_, count);
    position_ += count;
    return count;
  }
  size_t write(uint8_t value) {
    data_->push_back(static_cast<char>(value));
    return 1;
  }
  void close() {}

private:
  std::string* data_ = nullptr;
  size_t position_ = 0;
};

namespace fs {
class FS {
public:
  bool exists(const char* path) { return files.count(path) != 0; }
  bool remove(const char* path) { return files.erase(path) != 0; }
  File open(const char* path, const char* mode) {
    if (*mode == 'w') {
      files[path].clear();
      return File(&files[path]);
    }
    auto it = files.find(path);
    return it == files.end() ? File() : File(&it->second);
  }
  std::map<std::string, std::string> files;
};
}
