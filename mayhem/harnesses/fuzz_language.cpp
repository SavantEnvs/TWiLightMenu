// Fuzz the translation loader of the DSi-menu theme
// (romsel_dsimenutheme/arm9/source/language.cpp) through its public entry
// langInit(): the input is the language.ini it reads from
// nitro:/languages/<lang>/language.ini. Every STRING() of language.inl is
// looked up and run through getString()'s escape processing (\n, \a.., \d?,
// &lrm;/&rlm;) and blank-value fallback.
//
// langInit() opens the relative path "nitro:/languages/en/language.ini"
// (the shimmed ms() returns "en"); on Linux that is a legal relative path, so
// the harness works in a private scratch directory under $TMPDIR and writes
// the input there. The file is rewritten for every input.
#include "language.h"

#include <cstdint>
#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
	const char *tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/twl_langXXXXXX";
	if (!mkdtemp(&tmpl[0]) || chdir(tmpl.c_str()) != 0) abort();
	mkdir("nitro:", 0700);
	mkdir("nitro:/languages", 0700);
	mkdir("nitro:/languages/en", 0700);
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	FILE *f = fopen("nitro:/languages/en/language.ini", "wb");
	if (!f) abort();
	if (size) fwrite(data, 1, size, f);
	fclose(f);
	langInit();
	return 0;
}
