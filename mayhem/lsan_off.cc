// Leak detection is off for every fuzz target (leaks are not the bug class fuzzed here).
extern "C" int __lsan_is_turned_off() { return 1; }
