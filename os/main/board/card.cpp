// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
//
// Writing to the card and removing from it, for what the engine has no file open on
// (board.h says what each does). A file is written beside where it goes and put in place by
// the board's own task (card_arrived()).
#include "../board.h"

#include <cerrno>
#include <cstdio>
#include <dirent.h>
#include <memory>
#include <sys/stat.h>
#include <vector>
#include "esp_log.h"

namespace board {
namespace {

const char *const tag = "board";

}  // namespace

std::string arrival(const std::string &path) { return std::string(card_root) + "/" + path + ".arriving"; }

bool erase(const std::string &path) {
  const std::string full = std::string(card_root) + path;
  struct stat about {};
  if (stat(full.c_str(), &about) != 0) return errno == ENOENT;
  if (!S_ISDIR(about.st_mode)) return remove(full.c_str()) == 0;

  // What is in a folder goes first. The names are taken before anything is removed, so the
  // folder is not changed while it is being read.
  std::vector<std::string> names;
  {
    const std::unique_ptr<DIR, int (*)(DIR *)> entries(opendir(full.c_str()), closedir);
    for (const dirent *entry = entries ? readdir(entries.get()) : nullptr; entry; entry = readdir(entries.get())) {
      names.emplace_back(entry->d_name);
    }
  }
  bool all = true;
  for (const std::string &name : names) all = erase(path + "/" + name) && all;
  // The card's root is where it is mounted, and stays.
  return path.empty() ? all : rmdir(full.c_str()) == 0 && all;
}

bool put(const std::string &path, std::string_view bytes) {
  // Its folder, which a new card doesn't have.
  const size_t slash = path.rfind('/');
  if (slash != std::string::npos) mkdir((std::string(card_root) + "/" + path.substr(0, slash)).c_str(), 0775);

  const std::string into = arrival(path);
  bool written;
  {
    const std::unique_ptr<FILE, int (*)(FILE *)> file(fopen(into.c_str(), "wb"), fclose);
    written = file && fwrite(bytes.data(), 1, bytes.size(), file.get()) == bytes.size();
  }
  if (!written) {
    ESP_LOGE(tag, "Couldn't write %s to the card", path.c_str());
    remove(into.c_str());
    return false;
  }
  card_arrived(path);
  return true;
}

}  // namespace board
