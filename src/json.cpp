#include "uvm/json.hpp"
#include <cctype>
#include <cmath>
#include <sstream>

namespace uvm {
namespace {

class Parser {
public:
    explicit Parser(const std::string& text) : text_(text) {}

    JsonValue parse() {
        skipWhitespace();
        JsonValue value = parseValue();
        skipWhitespace();
        if (position_ != text_.size()) {
            fail("лишние символы после JSON-документа");
        }
        return value;
    }

private:
    const std::string& text_;
    std::size_t position_ = 0;

    void fail(const std::string& message) const {
        std::ostringstream out;
        out << "Ошибка JSON в позиции " << position_ << ": " << message;
        throw std::runtime_error(out.str());
    }

    void skipWhitespace() {
        while (position_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[position_]))) {
            ++position_;
        }
    }

    char current() const {
        if (position_ >= text_.size()) fail("неожиданный конец файла");
        return text_[position_];
    }

    void expect(char character) {
        if (current() != character) fail(std::string("ожидался символ '") + character + "'");
        ++position_;
    }

    JsonValue parseValue() {
        skipWhitespace();
        switch (current()) {
        case '{': return parseObject();
        case '[': return parseArray();
        case '"': return parseString();
        case 't': return parseLiteral("true", JsonValue::Type::Bool, true);
        case 'f': return parseLiteral("false", JsonValue::Type::Bool, false);
        case 'n': return parseLiteral("null", JsonValue::Type::Null, false);
        default: return parseNumber();
        }
    }

    JsonValue parseObject() {
        JsonValue value;
        value.type = JsonValue::Type::Object;
        expect('{');
        skipWhitespace();
        if (current() == '}') {
            ++position_;
            return value;
        }
        while (true) {
            skipWhitespace();
            std::string key = parseString().string;
            skipWhitespace();
            expect(':');
            value.object.emplace_back(key, parseValue());
            skipWhitespace();
            if (current() == ',') {
                ++position_;
                continue;
            }
            expect('}');
            break;
        }
        return value;
    }

    JsonValue parseArray() {
        JsonValue value;
        value.type = JsonValue::Type::Array;
        expect('[');
        skipWhitespace();
        if (current() == ']') {
            ++position_;
            return value;
        }
        while (true) {
            value.array.push_back(parseValue());
            skipWhitespace();
            if (current() == ',') {
                ++position_;
                continue;
            }
            expect(']');
            break;
        }
        return value;
    }

    JsonValue parseString() {
        expect('"');
        JsonValue value;
        value.type = JsonValue::Type::String;
        while (true) {
            if (position_ >= text_.size()) fail("строка не завершена");
            char character = text_[position_++];
            if (character == '"') break;
            if (character == '\\') {
                if (position_ >= text_.size()) fail("некорректная escape-последовательность");
                char escaped = text_[position_++];
                switch (escaped) {
                case '"': value.string.push_back('"'); break;
                case '\\': value.string.push_back('\\'); break;
                case '/': value.string.push_back('/'); break;
                case 'b': value.string.push_back('\b'); break;
                case 'f': value.string.push_back('\f'); break;
                case 'n': value.string.push_back('\n'); break;
                case 'r': value.string.push_back('\r'); break;
                case 't': value.string.push_back('\t'); break;
                default: fail("неподдерживаемая escape-последовательность");
                }
            } else {
                value.string.push_back(character);
            }
        }
        return value;
    }

    JsonValue parseLiteral(const std::string& literal, JsonValue::Type type, bool boolean) {
        if (text_.compare(position_, literal.size(), literal) != 0) {
            fail("неизвестное ключевое слово");
        }
        position_ += literal.size();
        JsonValue value;
        value.type = type;
        value.boolean = boolean;
        return value;
    }

    JsonValue parseNumber() {
        std::size_t start = position_;
        if (current() == '-' || current() == '+') ++position_;
        while (position_ < text_.size() &&
               (std::isdigit(static_cast<unsigned char>(text_[position_])) ||
                text_[position_] == '.' || text_[position_] == 'e' || text_[position_] == 'E' ||
                text_[position_] == '+' || text_[position_] == '-')) {
            ++position_;
        }
        if (start == position_) fail("ожидалось число");
        JsonValue value;
        value.type = JsonValue::Type::Number;
        value.number = std::stod(text_.substr(start, position_ - start));
        return value;
    }
};

} // namespace

long long JsonValue::asInt() const {
    if (type != Type::Number || std::floor(number) != number) {
        throw std::runtime_error("ожидалось целое число");
    }
    return static_cast<long long>(number);
}

const JsonValue* JsonValue::find(const std::string& key) const {
    for (const auto& pair : object) {
        if (pair.first == key) return &pair.second;
    }
    return nullptr;
}

JsonValue parseJson(const std::string& text) {
    return Parser(text).parse();
}

} // namespace uvm
