#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <rapidjson/document.h>

#include "core/expression/expression_engine.h"
#include "core/renderer/template_assembler.h"

namespace json = templatex_rapidjson;
using namespace templatex;

namespace {
using Clock = std::chrono::steady_clock;
using Samples = std::map<std::string, std::vector<double>>;

std::string Read(const char* path) {
  std::ifstream file(path);
  if (!file) {
    throw std::runtime_error(path);
  }
  return {std::istreambuf_iterator<char>(file), {}};
}

Value Convert(const json::Value& v) {
  if (v.IsObject()) {
    Value::Object object;
    for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
      object.emplace(i->name.GetString(), Convert(i->value));
    }
    return Value(std::move(object));
  }
  if (v.IsArray()) {
    Value::Array array;
    for (const auto& x : v.GetArray()) {
      array.push_back(Convert(x));
    }
    return Value(std::move(array));
  }
  if (v.IsString()) {
    return Value(std::string(v.GetString(), v.GetStringLength()));
  }
  if (v.IsNumber()) {
    return Value(v.GetDouble());
  }
  if (v.IsBool()) {
    return Value(v.GetBool());
  }
  return Value();
}

void Collect(const json::Value& value, std::vector<std::string>& expressions) {
  if (value.IsString()) {
    std::string source(value.GetString(), value.GetStringLength());
    if (source.starts_with("${theme.") && source.ends_with('}')) {
      expressions.push_back(source.substr(2, source.size() - 3));
    }
  }
  if (value.IsObject()) {
    for (auto i = value.MemberBegin(); i != value.MemberEnd(); ++i) {
      Collect(i->value, expressions);
    }
  }
  if (value.IsArray()) {
    for (const auto& x : value.GetArray()) {
      Collect(x, expressions);
    }
  }
}

void Check(const std::string& result) {
  if (result != "{}") {
    throw std::runtime_error(result);
  }
}
}  // namespace

int main(int argc, char** argv) {
  if (argc != 4) {
    return 2;
  }
  const auto expression = Read(argv[1]);
  const auto literal = Read(argv[2]);
  const auto theme = Read(argv[3]);
  json::Document input;
  json::Document tokens;
  input.Parse(expression.c_str());
  tokens.Parse(theme.c_str());
  std::vector<std::string> sources;
  Collect(input, sources);
  std::set<std::string> unique(sources.begin(), sources.end());
  std::vector<std::shared_ptr<const CompiledExpression>> compiled;
  for (const auto& source : sources) {
    std::shared_ptr<const CompiledExpression> result;
    if (!CompiledExpression::Compile(source, &result).ok()) {
      return 3;
    }
    compiled.push_back(std::move(result));
  }
  Value context(Value::Object{{"theme", Convert(tokens)}, {"data", Convert(input["data"])}});
  Samples samples;
  auto record = [&](const std::string& name, Clock::time_point start, int iteration) {
    if (iteration >= 50) {
      samples[name].push_back(
          std::chrono::duration<double, std::milli>(Clock::now() - start).count());
    }
  };
  for (int i = 0; i < 550; ++i) {
    for (int j = 0; j < 2; ++j) {
      const bool bound = (i + j) % 2 == 0;
      TemplateAssembler instance;
      Check(instance.UpdateTheme(theme));
      const auto start = Clock::now();
      Check(instance.Load(bound ? expression : literal));
      record(bound ? "load_expression" : "load_literal", start, i);
    }
    auto start = Clock::now();
    for (const auto& source : unique) {
      std::shared_ptr<const CompiledExpression> result;
      if (!CompiledExpression::Compile(source, &result).ok()) {
        return 4;
      }
    }
    record("compile_theme_unique", start, i);
    start = Clock::now();
    for (const auto& expression : compiled) {
      ExpressionResult result;
      if (!expression->Evaluate(context, &result).ok()) {
        return 5;
      }
    }
    record("evaluate_theme_occurrences", start, i);
  }
  std::cout << "{\"themeReferences\":" << sources.size()
            << ",\"uniqueThemeExpressions\":" << unique.size();
  for (auto& [name, values] : samples) {
    std::sort(values.begin(), values.end());
    double sum = 0;
    for (double v : values) {
      sum += v;
    }
    std::cout << ",\"" << name << "\":{\"n\":" << values.size()
              << ",\"p50_ms\":" << values[values.size() / 2]
              << ",\"p95_ms\":" << values[static_cast<size_t>((values.size() - 1) * 0.95)]
              << ",\"mean_ms\":" << sum / values.size() << "}";
  }
  std::cout << "}\n";
}
