#include "userscriptstore.h"

#include "common/persistence/textfile.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

void UserScriptStore::load(const std::string& folder, const std::string& statePath)
{
    m_scripts.clear();
    m_disabled.clear();
    if (const auto text = textfile::read(statePath)) {
        const nlohmann::json json = nlohmann::json::parse(*text, nullptr, false);
        if (json.is_object() && json.contains("disabled") && json["disabled"].is_array())
            for (const auto& file : json["disabled"])
                if (file.is_string()) m_disabled.push_back(file.get<std::string>());
    }
    std::error_code error;
    if (!fs::is_directory(folder, error)) return;
    for (const auto& entry : fs::directory_iterator(folder, error)) {
        if (!entry.is_regular_file(error) || entry.path().extension() != ".js") continue;
        const auto source = textfile::read(entry.path().string());
        if (!source) continue;
        Script script;
        script.file = entry.path().filename().string();
        script.source = *source;
        script.header = userscriptheader::parse(script.source);
        if (script.header.name.empty()) script.header.name = script.file;
        script.enabled = std::find(m_disabled.begin(), m_disabled.end(), script.file) == m_disabled.end();
        m_scripts.push_back(std::move(script));
    }
    std::sort(m_scripts.begin(), m_scripts.end(), [](const Script& a, const Script& b) { return a.file < b.file; });
}

bool UserScriptStore::saveState(const std::string& statePath) const
{
    // Only files that still exist keep their "off".
    std::vector<std::string> disabled;
    for (const auto& script : m_scripts)
        if (!script.enabled) disabled.push_back(script.file);
    const nlohmann::json json{{"version", 1}, {"disabled", disabled}};
    return textfile::writeAtomic(statePath, json.dump(1) + "\n");
}

const UserScriptStore::Script* UserScriptStore::find(std::string_view file) const
{
    for (const auto& script : m_scripts)
        if (script.file == file) return &script;
    return nullptr;
}

bool UserScriptStore::setEnabled(std::string_view file, bool enabled)
{
    for (auto& script : m_scripts) {
        if (script.file != file) continue;
        if (script.enabled == enabled) return false;
        script.enabled = enabled;
        return true;
    }
    return false;
}

std::string UserScriptStore::fileNameFor(std::string_view name) const
{
    std::string slug;
    for (unsigned char c : name) {
        if (std::isalnum(c)) slug += char(std::tolower(c));
        else if (!slug.empty() && slug.back() != '-') slug += '-';
    }
    while (!slug.empty() && slug.back() == '-') slug.pop_back();
    if (slug.empty()) slug = "script";
    std::string file = slug + ".user.js";
    for (int n = 2; find(file); ++n) file = slug + "-" + std::to_string(n) + ".user.js";
    return file;
}

std::string UserScriptStore::write(const std::string& folder, std::string_view file, std::string_view source)
{
    std::string name(file);
    if (name.empty()) {
        const auto header = userscriptheader::parse(source);
        name = fileNameFor(header.name);
    }
    // A plain file name only: nothing outside the scripts folder.
    if (name.find('/') != std::string::npos || name == "." || name == ".." || !name.ends_with(".js")) return {};
    if (!textfile::writeAtomic(folder + "/" + name, std::string(source))) return {};
    Script script;
    script.file = name;
    script.source = std::string(source);
    script.header = userscriptheader::parse(script.source);
    if (script.header.name.empty()) script.header.name = name;
    for (auto& existing : m_scripts) {
        if (existing.file != name) continue;
        script.enabled = existing.enabled;
        existing = std::move(script);
        return name;
    }
    m_scripts.push_back(std::move(script));
    std::sort(m_scripts.begin(), m_scripts.end(), [](const Script& a, const Script& b) { return a.file < b.file; });
    return name;
}

bool UserScriptStore::remove(const std::string& folder, std::string_view file)
{
    const auto it = std::find_if(m_scripts.begin(), m_scripts.end(), [&](const Script& s) { return s.file == file; });
    if (it == m_scripts.end()) return false;
    std::error_code error;
    fs::remove(fs::path(folder) / it->file, error);
    if (error) return false;
    m_scripts.erase(it);
    return true;
}

std::string UserScriptStore::templateSource()
{
    return "// ==UserScript==\n"
           "// @name        New script\n"
           "// @description What it does\n"
           "// @match       https://example.com/*\n"
           "// @run-at      document-end\n"
           "// ==/UserScript==\n"
           "\n"
           "(function () {\n"
           "    'use strict';\n"
           "    // Your code here. It runs on the pages @match names, after they loaded.\n"
           "})();\n";
}
