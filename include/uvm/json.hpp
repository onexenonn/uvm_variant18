#pragma once
#include <string>
#include <vector>
#include <utility>
#include <stdexcept>

namespace uvm {

class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolean = false;
    double number = 0.0;
    std::string string;
    std::vector<JsonValue> array;
    std::vector<std::pair<std::string, JsonValue>> object;

    bool isNumber() const { return type == Type::Number; }
    bool isString() const { return type == Type::String; }
    bool isArray() const { return type == Type::Array; }
    bool isObject() const { return type == Type::Object; }

    long long asInt() const;
    const JsonValue* find(const std::string& key) const;
};

JsonValue parseJson(const std::string& text);

} // namespace uvm
