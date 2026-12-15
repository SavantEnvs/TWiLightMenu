// Known-answer functional checks for the parsers the fuzz targets cover:
// CIniFile (universal/source/common/inifile.cpp), langInit()/getString()
// (romsel_dsimenutheme/arm9/source/language.cpp) and the NFTR FontGraphic
// loader (romsel_dsimenutheme/arm9/source/graphics/FontGraphic.cpp), run
// against upstream's own shipped language files and fonts.
//
// Usage: twl_selftest <repo root>. Prints one "ok"/"FAIL" line per check and
// a final "SELFTEST passed=<n> failed=<m>" line that mayhem/test.sh parses.
#include "common/inifile.h"
#include "graphics/FontGraphic.h"
#include "language.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

static int passed = 0, failed = 0;

#define CHECK_EQ(name, got, want) do { \
	auto g_ = (got); auto w_ = (want); \
	if (g_ == w_) { passed++; printf("ok   %s\n", name); } \
	else { failed++; std::ostringstream o_; o_ << "got [" << g_ << "] want [" << w_ << "]"; \
	       printf("FAIL %s: %s\n", name, o_.str().c_str()); } \
} while (0)

static void writeFile(const std::string &p, const std::string &s) {
	std::ofstream f(p, std::ios::binary); f << s;
}
static std::string readFile(const std::string &p) {
	std::ifstream f(p, std::ios::binary); std::ostringstream o; o << f.rdbuf(); return o.str();
}

static void testIni(const std::string &dir) {
	std::string p = dir + "/t.ini";
	writeFile(p, "; comment\n[SRLOADER]\nTHEME = 3\nHEX = 0x1F\nFAVS = a,bb,,ccc\nNAME=  spaced value  \n\n[OTHER]\nTHEME=9\n");
	CIniFile ini(p);
	CHECK_EQ("ini GetInt", ini.GetInt("SRLOADER", "THEME", -1), 3);
	CHECK_EQ("ini GetInt other section", ini.GetInt("OTHER", "THEME", -1), 9);
	CHECK_EQ("ini GetInt hex", ini.GetInt("SRLOADER", "HEX", -1), 31);
	CHECK_EQ("ini GetInt default", ini.GetInt("SRLOADER", "MISSING", 42), 42);
	CHECK_EQ("ini GetString trimmed", ini.GetString("SRLOADER", "NAME", "x"), std::string("spaced value"));
	CHECK_EQ("ini GetString missing section", ini.GetString("NOPE", "NAME", "dflt"), std::string("dflt"));
	std::vector<std::string> v;
	ini.GetStringVector("SRLOADER", "FAVS", v, ',');
	CHECK_EQ("ini vector size (empty items dropped)", v.size(), (size_t)3);
	CHECK_EQ("ini vector[2]", v.size() > 2 ? v[2] : std::string(), std::string("ccc"));
	ini.SetInt("SRLOADER", "THEME", 5);
	ini.SetString("NEW", "KEY", "val");
	std::string q = dir + "/t2.ini";
	ini.SaveIniFile(q);
	CIniFile re(q);
	CHECK_EQ("ini round-trip SetInt", re.GetInt("SRLOADER", "THEME", -1), 5);
	CHECK_EQ("ini round-trip new section", re.GetString("NEW", "KEY", ""), std::string("val"));
	CHECK_EQ("ini round-trip kept key", re.GetInt("OTHER", "THEME", -1), 9);
}

static void testLanguage(const std::string &root, const std::string &dir) {
	std::string old = getcwd(nullptr, 0) ? std::string(getcwd(nullptr, 0)) : std::string(".");
	if (chdir(dir.c_str()) != 0) { failed++; return; }
	mkdir("nitro:", 0700); mkdir("nitro:/languages", 0700); mkdir("nitro:/languages/en", 0700);
	const char *lp = "nitro:/languages/en/language.ini";

	// Upstream's French translation, loaded as the active language.
	writeFile(lp, readFile(root + "/romsel_dsimenutheme/nitrofiles/languages/fr/language.ini"));
	langInit();
	CHECK_EQ("lang fr BACK", STR_BACK, std::string("Retour"));
	CHECK_EQ("lang fr RESTART_AFTER_SAVING newline escapes", STR_RESTART_AFTER_SAVING,
		std::string("Apr\xc3\xa8s la sauvegarde, red\xc3\xa9marrez\nTWiLight Menu++ pour transf\xc3\xa9rer vos\ndonn\xc3\xa9""es sauvegard\xc3\xa9""es."));

	// Escapes, blank fallback and missing keys.
	writeFile(lp, "[LANGUAGE]\nBACK=A\\nB&lrmC&rlm\\aZ\nNOW_LOADING=\nPLEASE_WAIT=x\\dUy\n");
	langInit();
	CHECK_EQ("lang escapes", STR_BACK, std::string("A\nB\xe2\x80\x8e" "C\xe2\x80\x8f\xee\x80\x80" "Z"));
	CHECK_EQ("lang blank falls back to default", STR_NOW_LOADING, std::string("Now Loading..."));
	CHECK_EQ("lang \\dU escape", STR_PLEASE_WAIT, std::string("x\xee\x81\xb9" "y"));
	CHECK_EQ("lang missing key default", STR_NOW_SAVING, std::string("Now Saving..."));
	if (chdir(old.c_str()) != 0) failed++;
}

static void testFont(const std::string &root) {
	std::string p = root + "/romsel_dsimenutheme/nitrofiles/graphics/font/large.nftr";
	FontGraphic f(p.c_str(), true, false, false);
	CHECK_EQ("font height", (int)f.height(), 17);
	CHECK_EQ("font width Hello", f.calcWidth("Hello"), 36);
	CHECK_EQ("font width CJK+accents", f.calcWidth("\xe6\x97\xa5\xe6\x9c\xac \xc3\xa9"), 47);
	CHECK_EQ("font utf8to16", FontGraphic::utf8to16("a\xc3\xa9\xe6\x97\xa5") == std::u16string(u"aé日"), true);
	for (auto &row : FontGraphic::textBuf[0]) row = 0;
	f.print(0, 0, false, "Hi", Alignment::left, FontPalette::regular);
	unsigned long sum = 0, lit = 0;
	for (int i = 0; i < 256 * 192; i++) { sum += FontGraphic::textBuf[0][i] * (i % 251 + 1); lit += FontGraphic::textBuf[0][i] != 0; }
	CHECK_EQ("font print lit pixels", lit, 74UL);
	CHECK_EQ("font print checksum", sum, 8743UL);
}

int main(int argc, char **argv) {
	char *rp = realpath(argc > 1 ? argv[1] : ".", nullptr);
	if (!rp) { perror("realpath"); return 2; }
	std::string root = rp;
	free(rp);
	const char *td = getenv("TMPDIR");
	std::string t = std::string(td && *td ? td : "/tmp") + "/twl_selftestXXXXXX";
	if (!mkdtemp(&t[0])) { perror("mkdtemp"); return 2; }
	testIni(t);
	testLanguage(root, t);
	testFont(root);
	printf("SELFTEST passed=%d failed=%d\n", passed, failed);
	return failed ? 1 : 0;
}
