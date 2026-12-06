#include <filesystem>
#include <fstream>
#include <random>

#include "core/base/binary_io.h"
#include "core/binary/binary_template.h"

namespace templatex {
namespace {
namespace fs = std::filesystem;

uint64_t Hash(std::string_view bytes, uint64_t hash = 14695981039346656037ull) {
  for (unsigned char c : bytes) {
    hash = (hash ^ c) * 1099511628211ull;
  }
  return hash;
}

// A single atomic record binds the content fingerprint and payload. I/O failures
// are cache misses and never prevent using the freshly compiled template.
bool Read(const fs::path& path, uint64_t source, std::string* bytes) {
  std::ifstream f(path, std::ios::binary | std::ios::ate);
  auto n = f.tellg();
  if (n < 8 || n > 4 * 1024 * 1024 + 8) {
    return false;
  }
  std::string record(n, '\0');
  if (!f.seekg(0).read(record.data(), n)) {
    return false;
  }
  wire::Reader r{record};
  auto checksum = r.Get(8);
  if (checksum != Hash(r.bytes, source) || !ValidateBinaryTemplate(r.bytes).ok()) {
    return false;
  }
  bytes->assign(r.bytes);
  return true;
}

void Write(const fs::path& path, uint64_t source, const std::string& bytes) {
  fs::create_directories(path.parent_path());
  auto temp = path.parent_path() / ("tmp-" + std::to_string(std::random_device{}()));
  if (!fs::create_directory(temp)) {
    return;
  }

  struct Cleanup {
    fs::path dir;

    ~Cleanup() {
      std::error_code ec;
      fs::remove_all(dir, ec);
    }
  } cleanup{temp};

  auto file = temp / "payload";
  std::ofstream out(file, std::ios::binary);
  wire::Writer header;
  header.Put(Hash(bytes, source), 8);
  out.write(header.bytes.data(), 8).write(bytes.data(), bytes.size());
  out.close();
  if (out) {
    fs::rename(file, path);
  }
}
}  // namespace

Status CompileTemplateToBinaryCached(std::string_view json, std::string_view directory,
                                     std::string* bytes) {
  if (!bytes) {
    return Status::InvalidArgument("missing binary output");
  }
  if (directory.empty()) {
    return CompileTemplateToBinary(json, bytes);
  }
  uint64_t source = Hash(json);
  fs::path path;
  try {
    path = fs::path(directory) / (std::to_string(source) + ".txcache");
    if (Read(path, source, bytes)) {
      return Status::Ok();
    }
  } catch (const std::exception&) {
  }
  auto status = CompileTemplateToBinary(json, bytes);
  if (status.ok()) {
    try {
      Write(path, source, *bytes);
    } catch (const std::exception&) {
    }
  }
  return status;
}
}  // namespace templatex
