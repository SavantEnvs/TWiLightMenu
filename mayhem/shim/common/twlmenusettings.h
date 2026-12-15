// Host stand-in for common/twlmenusettings.h: language.cpp only asks for the
// GUI language code, which selects nitro:/languages/<code>/language.ini.
#pragma once
#include <string>
struct TWLSettingsShim {
	std::string getGuiLanguageString() { return "en"; }
};
inline TWLSettingsShim &ms() { static TWLSettingsShim s; return s; }
