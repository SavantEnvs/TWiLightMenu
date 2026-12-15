// Host stand-in for common/systemdetails.h: there is no DS "common cache",
// so FontGraphic always allocates its own buffers.
#pragma once
#include <nds.h>
struct SysShim {
	void *getDataFromCommonCache(u32) { return nullptr; }
	void *allocCommonCache(u32, u32) { return nullptr; }
	bool isRegularDS() { return false; }
};
inline SysShim &sys() { static SysShim s; return s; }
