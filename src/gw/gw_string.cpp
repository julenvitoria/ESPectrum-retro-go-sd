/*
 * The C++ runtime bits ESPectrum's std::string and std::vector need. A core
 * links no libstdc++ (-nostdlib), so std::string's members are instantiated
 * here, and the few error paths they have just stop.
 */
#include <string>
#include <stdio.h>

template class std::__cxx11::basic_string<char>;

namespace std {
void __throw_length_error(const char *s) { printf("zx: length_error %s\n", s); for (;;); }
void __throw_logic_error(const char *s) { printf("zx: logic_error %s\n", s); for (;;); }
void __throw_out_of_range_fmt(const char *s, ...) { printf("zx: out_of_range %s\n", s); for (;;); }
void __throw_out_of_range(const char *s) { printf("zx: out_of_range %s\n", s); for (;;); }
void __throw_bad_alloc() { printf("zx: bad_alloc\n"); for (;;); }
void __throw_bad_array_new_length() { printf("zx: bad_array_new_length\n"); for (;;); }
void __throw_invalid_argument(const char *s) { printf("zx: invalid_argument %s\n", s); for (;;); }
}
