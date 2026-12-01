#pragma once

#include <cstdio>
#include <cstring>
#include <cmath>
#include <fstream>
#include <iterator>
#include <locale>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

struct vehicle_object_record {
    std::string type;
    std::string properties_json;
    std::map<std::string, std::string> parsed_properties;

    vehicle_object_record() : properties_json("{}") {}
};

namespace vehicle_objects_json {

inline void skip_whitespace(const std::string& json, size_t& pos)
{
    while (pos < json.size() &&
           (json[pos] == ' ' || json[pos] == '\t' ||
            json[pos] == '\r' || json[pos] == '\n')) {
        ++pos;
    }
}

inline bool append_utf8(unsigned int codepoint, std::string& output)
{
    if (codepoint <= 0x7f) {
        output.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7ff) {
        output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0xffff) {
        output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0x10ffff) {
        output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else {
        return false;
    }
    return true;
}

inline bool parse_hex_quad(const std::string& json, size_t& pos, unsigned int& value)
{
    if (pos + 4 > json.size()) return false;
    value = 0;
    for (int i = 0; i < 4; ++i) {
        const char ch = json[pos++];
        value <<= 4;
        if (ch >= '0' && ch <= '9') value |= static_cast<unsigned int>(ch - '0');
        else if (ch >= 'a' && ch <= 'f') value |= static_cast<unsigned int>(ch - 'a' + 10);
        else if (ch >= 'A' && ch <= 'F') value |= static_cast<unsigned int>(ch - 'A' + 10);
        else return false;
    }
    return true;
}

inline bool parse_string(const std::string& json, size_t& pos, std::string* decoded)
{
    if (pos >= json.size() || json[pos] != '"') return false;
    ++pos;
    if (decoded) decoded->clear();

    while (pos < json.size()) {
        const unsigned char ch = static_cast<unsigned char>(json[pos++]);
        if (ch == '"') return true;
        if (ch < 0x20) return false;
        if (ch != '\\') {
            if (decoded) decoded->push_back(static_cast<char>(ch));
            continue;
        }

        if (pos >= json.size()) return false;
        const char escaped = json[pos++];
        char decoded_char = 0;
        switch (escaped) {
            case '"': decoded_char = '"'; break;
            case '\\': decoded_char = '\\'; break;
            case '/': decoded_char = '/'; break;
            case 'b': decoded_char = '\b'; break;
            case 'f': decoded_char = '\f'; break;
            case 'n': decoded_char = '\n'; break;
            case 'r': decoded_char = '\r'; break;
            case 't': decoded_char = '\t'; break;
            case 'u': {
                unsigned int codepoint;
                if (!parse_hex_quad(json, pos, codepoint)) return false;
                if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
                    if (pos + 2 > json.size() || json[pos] != '\\' || json[pos + 1] != 'u') return false;
                    pos += 2;
                    unsigned int low_surrogate;
                    if (!parse_hex_quad(json, pos, low_surrogate) ||
                        low_surrogate < 0xdc00 || low_surrogate > 0xdfff) {
                        return false;
                    }
                    codepoint = 0x10000 + ((codepoint - 0xd800) << 10) +
                                (low_surrogate - 0xdc00);
                } else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
                    return false;
                }
                if (decoded && !append_utf8(codepoint, *decoded)) return false;
                continue;
            }
            default: return false;
        }
        if (decoded) decoded->push_back(decoded_char);
    }
    return false;
}

inline bool parse_number(const std::string& json, size_t& pos)
{
    const size_t start = pos;
    if (pos < json.size() && json[pos] == '-') ++pos;
    if (pos >= json.size()) return false;

    if (json[pos] == '0') {
        ++pos;
    } else {
        if (json[pos] < '1' || json[pos] > '9') return false;
        while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') ++pos;
    }

    if (pos < json.size() && json[pos] == '.') {
        ++pos;
        const size_t fraction_start = pos;
        while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') ++pos;
        if (pos == fraction_start) return false;
    }

    if (pos < json.size() && (json[pos] == 'e' || json[pos] == 'E')) {
        ++pos;
        if (pos < json.size() && (json[pos] == '+' || json[pos] == '-')) ++pos;
        const size_t exponent_start = pos;
        while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') ++pos;
        if (pos == exponent_start) return false;
    }
    return pos > start;
}

inline bool parse_value(const std::string& json, size_t& pos);

inline bool parse_object(const std::string& json, size_t& pos)
{
    if (pos >= json.size() || json[pos] != '{') return false;
    ++pos;
    skip_whitespace(json, pos);
    if (pos < json.size() && json[pos] == '}') {
        ++pos;
        return true;
    }

    while (pos < json.size()) {
        if (!parse_string(json, pos, nullptr)) return false;
        skip_whitespace(json, pos);
        if (pos >= json.size() || json[pos++] != ':') return false;
        skip_whitespace(json, pos);
        if (!parse_value(json, pos)) return false;
        skip_whitespace(json, pos);
        if (pos < json.size() && json[pos] == '}') {
            ++pos;
            return true;
        }
        if (pos >= json.size() || json[pos++] != ',') return false;
        skip_whitespace(json, pos);
    }
    return false;
}

inline bool parse_array(const std::string& json, size_t& pos)
{
    if (pos >= json.size() || json[pos] != '[') return false;
    ++pos;
    skip_whitespace(json, pos);
    if (pos < json.size() && json[pos] == ']') {
        ++pos;
        return true;
    }

    while (pos < json.size()) {
        if (!parse_value(json, pos)) return false;
        skip_whitespace(json, pos);
        if (pos < json.size() && json[pos] == ']') {
            ++pos;
            return true;
        }
        if (pos >= json.size() || json[pos++] != ',') return false;
        skip_whitespace(json, pos);
    }
    return false;
}

inline bool parse_value(const std::string& json, size_t& pos)
{
    skip_whitespace(json, pos);
    if (pos >= json.size()) return false;
    if (json[pos] == '"') return parse_string(json, pos, nullptr);
    if (json[pos] == '{') return parse_object(json, pos);
    if (json[pos] == '[') return parse_array(json, pos);
    if (json.compare(pos, 4, "true") == 0) {
        pos += 4;
        return true;
    }
    if (json.compare(pos, 5, "false") == 0) {
        pos += 5;
        return true;
    }
    if (json.compare(pos, 4, "null") == 0) {
        pos += 4;
        return true;
    }
    return parse_number(json, pos);
}

inline bool parse_properties(const std::string& json, size_t& pos,
                             std::map<std::string, std::string>& properties)
{
    if (pos >= json.size() || json[pos] != '{') return false;
    ++pos;
    skip_whitespace(json, pos);
    if (pos < json.size() && json[pos] == '}') {
        ++pos;
        return true;
    }

    while (pos < json.size()) {
        std::string key;
        if (!parse_string(json, pos, &key)) return false;
        skip_whitespace(json, pos);
        if (pos >= json.size() || json[pos++] != ':') return false;
        skip_whitespace(json, pos);

        const size_t value_start = pos;
        if (!parse_value(json, pos)) return false;
        if (!properties.insert(std::make_pair(
                key, json.substr(value_start, pos - value_start))).second) {
            return false;
        }

        skip_whitespace(json, pos);
        if (pos < json.size() && json[pos] == '}') {
            ++pos;
            return true;
        }
        if (pos >= json.size() || json[pos++] != ',') return false;
        skip_whitespace(json, pos);
    }
    return false;
}

inline bool parse_object_record(const std::string& json, size_t& pos,
                                vehicle_object_record& object)
{
    if (pos >= json.size() || json[pos] != '{') return false;
    ++pos;
    skip_whitespace(json, pos);
    bool has_type = false;
    bool has_properties = false;

    while (pos < json.size() && json[pos] != '}') {
        std::string key;
        if (!parse_string(json, pos, &key)) return false;
        skip_whitespace(json, pos);
        if (pos >= json.size() || json[pos++] != ':') return false;
        skip_whitespace(json, pos);

        if (key == "type") {
            if (has_type || !parse_string(json, pos, &object.type)) return false;
            has_type = true;
        } else if (key == "properties") {
            if (has_properties || pos >= json.size() || json[pos] != '{') return false;
            const size_t properties_start = pos;
            if (!parse_properties(json, pos, object.parsed_properties)) return false;
            object.properties_json.assign(json, properties_start, pos - properties_start);
            has_properties = true;
        } else if (!parse_value(json, pos)) {
            return false;
        }

        skip_whitespace(json, pos);
        if (pos < json.size() && json[pos] == '}') break;
        if (pos >= json.size() || json[pos++] != ',') return false;
        skip_whitespace(json, pos);
    }

    if (!has_type || !has_properties || pos >= json.size() || json[pos] != '}') return false;
    ++pos;
    return true;
}

inline bool parse_objects_array(const std::string& json, size_t& pos,
                                std::vector<vehicle_object_record>& objects)
{
    if (pos >= json.size() || json[pos] != '[') return false;
    ++pos;
    skip_whitespace(json, pos);
    if (pos < json.size() && json[pos] == ']') {
        ++pos;
        return true;
    }

    while (pos < json.size()) {
        vehicle_object_record object;
        if (!parse_object_record(json, pos, object)) return false;
        objects.push_back(object);
        skip_whitespace(json, pos);
        if (pos < json.size() && json[pos] == ']') {
            ++pos;
            return true;
        }
        if (pos >= json.size() || json[pos++] != ',') return false;
        skip_whitespace(json, pos);
    }
    return false;
}

inline bool parse(const std::string& json, std::vector<vehicle_object_record>& objects,
                  std::string& error)
{
    std::vector<vehicle_object_record> parsed_objects;
    size_t pos = 0;
    skip_whitespace(json, pos);
    if (pos >= json.size() || json[pos++] != '{') {
        error = "expected a JSON object";
        return false;
    }

    bool found_objects = false;
    skip_whitespace(json, pos);
    while (pos < json.size() && json[pos] != '}') {
        std::string key;
        if (!parse_string(json, pos, &key)) {
            error = "invalid top-level key";
            return false;
        }
        skip_whitespace(json, pos);
        if (pos >= json.size() || json[pos++] != ':') {
            error = "expected ':' after top-level key";
            return false;
        }
        skip_whitespace(json, pos);

        if (key == "objects") {
            if (found_objects || !parse_objects_array(json, pos, parsed_objects)) {
                error = "invalid objects array";
                return false;
            }
            found_objects = true;
        } else if (!parse_value(json, pos)) {
            error = "invalid JSON value";
            return false;
        }

        skip_whitespace(json, pos);
        if (pos < json.size() && json[pos] == '}') break;
        if (pos >= json.size() || json[pos++] != ',') {
            error = "expected ',' between top-level values";
            return false;
        }
        skip_whitespace(json, pos);
    }

    if (pos >= json.size() || json[pos++] != '}') {
        error = "unterminated top-level object";
        return false;
    }
    skip_whitespace(json, pos);
    if (pos != json.size()) {
        error = "unexpected content after top-level object";
        return false;
    }

    objects.swap(parsed_objects);
    error.clear();
    return true;
}

inline bool load_file(const std::string& path, std::vector<vehicle_object_record>& objects,
                      std::string& error)
{
    std::ifstream input(path.c_str(), std::ios::binary);
    if (!input) {
        error = "could not open file";
        return false;
    }
    const std::string json((std::istreambuf_iterator<char>(input)),
                           std::istreambuf_iterator<char>());
    if (input.bad()) {
        error = "failed while reading file";
        return false;
    }
    return parse(json, objects, error);
}

inline bool get_raw_property(const vehicle_object_record& object, const std::string& key,
                             std::string& value_json)
{
    const std::map<std::string, std::string>::const_iterator property =
        object.parsed_properties.find(key);
    if (property == object.parsed_properties.end()) return false;
    value_json = property->second;
    return true;
}

inline bool get_number_value(const vehicle_object_record& object, const std::string& key,
                             double& value)
{
    std::string raw_value;
    if (!get_raw_property(object, key, raw_value)) return false;

    size_t pos = 0;
    skip_whitespace(raw_value, pos);
    if (!parse_number(raw_value, pos)) return false;
    skip_whitespace(raw_value, pos);
    if (pos != raw_value.size()) return false;

    std::istringstream input(raw_value);
    input.imbue(std::locale::classic());
    double parsed_value;
    if (!(input >> parsed_value)) return false;
    input >> std::ws;
    if (!input.eof()) return false;
    value = parsed_value;
    return true;
}

inline bool get_float(const vehicle_object_record& object, const std::string& key,
                      float& value)
{
    double parsed_value;
    if (!get_number_value(object, key, parsed_value) ||
        parsed_value < -std::numeric_limits<float>::max() ||
        parsed_value > std::numeric_limits<float>::max()) {
        return false;
    }
    value = static_cast<float>(parsed_value);
    return true;
}

inline bool get_int(const vehicle_object_record& object, const std::string& key, int& value)
{
    double parsed_value;
    if (!get_number_value(object, key, parsed_value) ||
        std::floor(parsed_value) != parsed_value ||
        parsed_value < std::numeric_limits<int>::min() ||
        parsed_value > std::numeric_limits<int>::max()) {
        return false;
    }
    value = static_cast<int>(parsed_value);
    return true;
}

inline bool get_string(const vehicle_object_record& object, const std::string& key,
                       std::string& value)
{
    std::string raw_value;
    if (!get_raw_property(object, key, raw_value)) return false;
    size_t pos = 0;
    skip_whitespace(raw_value, pos);
    if (!parse_string(raw_value, pos, &value)) return false;
    skip_whitespace(raw_value, pos);
    return pos == raw_value.size();
}

inline bool get_boolean(const vehicle_object_record& object, const std::string& key,
                        bool& value)
{
    std::string raw_value;
    if (!get_raw_property(object, key, raw_value)) return false;
    size_t pos = 0;
    skip_whitespace(raw_value, pos);
    if (raw_value.compare(pos, 4, "true") == 0) {
        pos += 4;
        value = true;
    } else if (raw_value.compare(pos, 5, "false") == 0) {
        pos += 5;
        value = false;
    } else {
        return false;
    }
    skip_whitespace(raw_value, pos);
    return pos == raw_value.size();
}

inline bool is_objects_array_key_line(const char* line)
{
    const char* pos = line;
    while (*pos == ' ' || *pos == '\t') ++pos;
    if (pos[0] != '"' || std::strncmp(pos, "\"objects\"", 9) != 0) return false;
    pos += 9;
    while (*pos == ' ' || *pos == '\t') ++pos;
    if (*pos++ != ':') return false;
    while (*pos == ' ' || *pos == '\t') ++pos;
    return *pos == '[';
}

inline bool write_json_string(FILE* file, const std::string& value)
{
    if (fputc('"', file) == EOF) return false;
    for (size_t i = 0; i < value.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(value[i]);
        switch (ch) {
            case '"': if (fputs("\\\"", file) == EOF) return false; break;
            case '\\': if (fputs("\\\\", file) == EOF) return false; break;
            case '\b': if (fputs("\\b", file) == EOF) return false; break;
            case '\f': if (fputs("\\f", file) == EOF) return false; break;
            case '\n': if (fputs("\\n", file) == EOF) return false; break;
            case '\r': if (fputs("\\r", file) == EOF) return false; break;
            case '\t': if (fputs("\\t", file) == EOF) return false; break;
            default:
                if (ch < 0x20) {
                    if (fprintf(file, "\\u%04x", ch) < 0) return false;
                } else if (fputc(ch, file) == EOF) {
                    return false;
                }
        }
    }
    return fputc('"', file) != EOF;
}

inline bool write_array(FILE* file, const std::vector<vehicle_object_record>& objects)
{
    if (fputs("  \"objects\": [\n", file) == EOF) return false;
    for (size_t i = 0; i < objects.size(); ++i) {
        size_t pos = 0;
        skip_whitespace(objects[i].properties_json, pos);
        if (pos >= objects[i].properties_json.size() ||
            objects[i].properties_json[pos] != '{' ||
            !parse_object(objects[i].properties_json, pos)) {
            return false;
        }
        skip_whitespace(objects[i].properties_json, pos);
        if (pos != objects[i].properties_json.size()) return false;

        if (fputs("    {\"type\":", file) == EOF ||
            !write_json_string(file, objects[i].type) ||
            fprintf(file, ",\"properties\":%s}%s\n",
                    objects[i].properties_json.c_str(),
                    (i + 1 < objects.size()) ? "," : "") < 0) {
            return false;
        }
    }
    return fputs("  ]\n", file) != EOF;
}

} // namespace vehicle_objects_json
