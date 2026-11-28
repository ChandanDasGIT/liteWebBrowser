#pragma once

#include "common/userScripts/userscriptheader.h"

#include <string>
#include <string_view>
#include <vector>

// The user scripts: every .js file in the scripts folder (written in LiteWeb or any editor), plus
// which of them are switched off, in userscripts.json. New files are on.
class UserScriptStore {
public:
    struct Script {
        std::string file;                   // file name in the folder
        std::string source;
        userscriptheader::Header header;
        bool enabled = true;
    };

    // Reads the folder and the on/off states. A missing folder or file leaves no scripts / all on.
    void load(const std::string& folder, const std::string& statePath);
    bool saveState(const std::string& statePath) const;

    const std::vector<Script>& scripts() const noexcept { return m_scripts; }
    const Script* find(std::string_view file) const;
    bool setEnabled(std::string_view file, bool enabled);

    // Writes a script: into its file, or for a new one (empty file name) into a new file named
    // after its @name. Returns the file name, empty if it could not be written.
    std::string write(const std::string& folder, std::string_view file, std::string_view source);
    bool remove(const std::string& folder, std::string_view file);

    // "My Script!" -> "my-script.user.js", or with "-2", "-3", ... when that name is taken.
    std::string fileNameFor(std::string_view name) const;
    static std::string templateSource();

private:
    std::vector<Script> m_scripts;
    std::vector<std::string> m_disabled;
};
