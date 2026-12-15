// Fuzz the NFTR font loader used by the Acekard/R4 themes
// (romsel_aktheme/arm9/source/graphics/FontGraphic.cpp; romsel_r4theme has the
// same file). It is a separate implementation from the DSi-menu theme's loader
// (FontGraphic(paths) constructor, no tile cache). The input is a
// .nftr file as read from the SD card / nitroFS. The loader parses the FINF,
// CGLP (glyphs), CWDH (widths) and CMAP chunk chain, then calcWidth()/print()
// map UTF-8 text (Latin, CJK, Arabic shaping, RTL) to glyphs and blit them.
#include "graphics/FontGraphic.h"

#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>
#include <unistd.h>

static const char kText[] = "Hello, w\xc3\xb6rld! \xe6\x97\xa5\xe6\x9c\xac (\xd9\x85\xd8\xb1\xd8\xad\xd8\xa8\xd8\xa7 123)\n\xef\xbf\xbd?";

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
	const char *tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/twl_fontakXXXXXX";
	int fd = mkstemp(&tmpl[0]);
	if (fd < 0) abort();
	close(fd);
	g_path = tmpl;
	return 0;
}

// Inputs of 0x1A bytes or fewer cannot reach anything past the first
// division in the loader (romsel_aktheme/.../FontGraphic.cpp:116,
// `(chunkSize - 0x10) / tileSize`). The loader reads one byte at 0x14 and
// seeks relative to it, so the 2-byte tileSize field starts at offset
// 0x1A or later. A file that ends there leaves the member at its default 0,
// and the division traps for every such input, whatever the bytes are.
// libFuzzer runs the empty input before anything else, so without this cut
// the target dies before its first iteration. That division by zero is still
// reachable and reported from longer inputs whose tileSize field is 0.
// Every truncated file from 0x1B bytes up goes to the loader.
static const size_t kMinReachingSize = 0x1B;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	if (size < kMinReachingSize) return -1;
	FILE *f = fopen(g_path.c_str(), "wb");
	if (!f) abort();
	if (size) fwrite(data, 1, size, f);
	fclose(f);
	FontGraphic font(std::vector<std::string>{g_path});
	font.calcWidth(kText);
	font.print(0, 0, false, kText, Alignment::left, FontPalette::black);
	font.print(128, 16, false, kText, Alignment::center, FontPalette::black);
	font.print(250, 32, false, kText, Alignment::right, FontPalette::black, true);
	return 0;
}
