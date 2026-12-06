#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

#include "core/binary/binary_template.h"
#include "core/value/value.h"

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "usage: templatex_compiler <input.json> <output.txb>\n";
    return 2;
  }
  std::ifstream input(argv[1], std::ios::binary | std::ios::ate);
  auto size = input.tellg();
  if (size < 0 || size > templatex::kMaxJsonBytes) {
    std::cerr << "invalid input file or size\n";
    return 1;
  }
  std::string json(size, '\0');
  std::string bytes;
  if (!input.seekg(0).read(json.data(), size)) {
    std::cerr << "input read failed\n";
    return 1;
  }
  auto status = templatex::CompileTemplateToBinary(json, &bytes);
  if (!status.ok()) {
    std::cerr << status.message() << "\n";
    return 1;
  }
  std::ofstream output(argv[2], std::ios::binary);
  output.write(bytes.data(), bytes.size());
  output.close();
  if (!output) {
    std::cerr << "output write failed\n";
    return 1;
  }
  std::cout << json.size() << " input bytes, " << bytes.size() << " output bytes (" << std::fixed
            << std::setprecision(1) << 100.0 * bytes.size() / json.size() << "% of input)\n";
}
