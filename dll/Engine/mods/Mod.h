#pragma once
// Base class of every ported mod: one section of the settings (Load / Save). The menu for them is written in the mod's own UI files.

#include "Engine/core/Yaml.h"

namespace t8e {

class Mod {
public:
    virtual ~Mod() = default;

    virtual const char* SettingsKey() const = 0; // short name: the settings are saved as x_en_<name>_<setting>
    virtual void Load(const YAML::Node& section) = 0;
    virtual void Save(YAML::Node section) const = 0;
};

} // namespace t8e
