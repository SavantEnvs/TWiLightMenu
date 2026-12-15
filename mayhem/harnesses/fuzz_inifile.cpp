// Fuzz the shared INI parser (universal/source/common/inifile.cpp), used for
// settings.ini, per-game settings, theme configs and translations. The input
// is the INI file: load it, read fixed and input-derived keys (string, int,
// vector), modify it and save it back (the rewrite path).
#include "common/inifile.h"

#include <cstdint>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include <vector>

static std::string g_in, g_out;

static std::string mktemp_file(const char *name) {
	const char *tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/" + name + "XXXXXX";
	int fd = mkstemp(&tmpl[0]);
	if (fd < 0) abort();
	close(fd);
	return tmpl;
}

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
	g_in = mktemp_file("twl_ini_in");
	g_out = mktemp_file("twl_ini_out");
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	FILE *f = fopen(g_in.c_str(), "wb");
	if (!f) abort();
	if (size) fwrite(data, 1, size, f);
	fclose(f);

	CIniFile ini(g_in);
	ini.GetString("LANGUAGE", "BACK", "Back");
	ini.GetInt("SRLOADER", "THEME", 0);
	ini.GetInt("NDS-BOOTSTRAP", "DEBUG", -1);
	std::vector<std::string> v;
	ini.GetStringVector("SRLOADER", "FAVORITES", v, ',');

	// Use the first line's text as a section/key so lookups follow the input.
	std::string first(reinterpret_cast<const char *>(data), size);
	size_t nl = first.find('\n');
	if (nl != std::string::npos) first.resize(nl);
	if (first.size() > 64) first.resize(64);
	std::string key = ini.GetString(first, first, "");
	ini.GetInt(first, key, 7);

	ini.SetString("SRLOADER", "LAST", key);
	ini.SetInt(first, "COUNT", (int)v.size());
	ini.SetStringVector("SRLOADER", "FAVORITES", v, ',');
	ini.SaveIniFile(g_out);
	return 0;
}
