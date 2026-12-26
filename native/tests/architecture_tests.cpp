#include <iostream>
#include <string_view>

int main() {
    const char* architecture = "unknown";
#if defined(_M_X64) || defined(__x86_64__) || defined(__amd64__)
    architecture = "x86_64";
#elif defined(_M_ARM64) || defined(__aarch64__) || defined(__arm64__)
    architecture = "aarch64";
#elif defined(_M_IX86) || defined(__i386__)
    architecture = "x86";
#elif defined(__arm__)
    architecture = "arm";
#endif

    std::cout << "Mo2-3D native architecture: " << architecture
              << " (" << sizeof(void*) * 8 << "-bit pointers)\n";

    if (architecture == std::string_view{"unknown"} ||
        sizeof(void*) != 8) {
        std::cerr << "Unsupported or unrecognized native architecture.\n";
        return 1;
    }
    return 0;
}
