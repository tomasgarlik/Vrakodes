#pragma once

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
#include "json.hpp"

using json = nlohmann::json;

struct vehicle_object {
    std::string type;
    json properties = json::object();

    int getint(const std::string& key, int default_val = 0) const {
        if (!properties.is_object() || !properties.contains(key)) return default_val;
        const auto& val = properties[key];
        if (val.is_number_integer()) return val.get<int>();
        if (val.is_number_float())   return static_cast<int>(val.get<float>());
        return default_val;
    }

    float getfloat(const std::string& key, float default_val = 0.0f) const {
        if (!properties.is_object() || !properties.contains(key)) return default_val;
        const auto& val = properties[key];
        if (val.is_number()) return val.get<float>();
        return default_val;
    }

    std::string getstr(const std::string& key, const std::string& default_val = "") const {
        if (!properties.is_object() || !properties.contains(key)) return default_val;
        const auto& val = properties[key];
        if (val.is_string()) return val.get<std::string>();
        return default_val;
    }

    bool getbool(const std::string& key, bool default_val = false) const {
        if (!properties.is_object() || !properties.contains(key)) return default_val;
        const auto& val = properties[key];
        if (val.is_boolean()) return val.get<bool>();
        return default_val;
    }
};

namespace vehicle_objects_json {

inline bool parse_from_json(const json& root, std::vector<vehicle_object>& objects, std::string& error);

inline bool is_objects_array_key_line(const char* line) {
    return line && strstr(line, "\"objects\"") != nullptr;
}

inline bool write_json_string(FILE* file, const std::string& value) {
    const std::string dumped = json(value).dump();
    return fputs(dumped.c_str(), file) != EOF;
}

inline bool load_file(const char* path, std::vector<vehicle_object>& objects, std::string& error) {
    std::ifstream file(path);
    if (!file.is_open()) {
        error = "Unable to open JSON file";
        return false;
    }

    json root;
    try {
        file >> root;
    } catch (const std::exception& exception) {
        error = exception.what();
        return false;
    }

    return parse_from_json(root, objects, error);
}

inline bool parse_from_json(const json& root, std::vector<vehicle_object>& objects, std::string& error) {
    objects.clear();
    if (!root.is_object()) {
        error = "Root is not a JSON object";
        return false;
    }
    if (!root.contains("objects")) {
        error.clear();
        return true;
    }
    if (!root["objects"].is_array()) {
        error = "'objects' is not an array";
        return false;
    }

    for (const auto& item : root["objects"]) {
        if (!item.is_object() || !item.contains("type") || !item["type"].is_string()) {
            error = "Object is missing valid 'type'";
            return false;
        }

        vehicle_object obj;
        obj.type = item["type"].get<std::string>();

        if (item.contains("properties") && item["properties"].is_object()) {
            obj.properties = item["properties"];
        }
        objects.push_back(std::move(obj));
    }

    error.clear();
    return true;
}

inline bool write_array(FILE* file, const std::vector<vehicle_object>& objects) {
    json arr = json::array();
    for (const auto& obj : objects) {
        arr.push_back({
            {"type", obj.type},
            {"properties", obj.properties}
        });
    }
    std::string dumped = "  \"objects\": " + arr.dump(2) + "\n";
    return fputs(dumped.c_str(), file) != EOF;
}

} // namespace vehicle_objects_json