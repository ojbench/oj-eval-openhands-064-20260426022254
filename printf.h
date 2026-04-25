#pragma once
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <exception>
#include <iostream>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <type_traits>
#include <cstdint>

namespace sjtu {

using sv_t = std::string_view;

struct format_error : std::exception {
public:
    format_error(const char *msg = "invalid format") : msg(msg) {}
    auto what() const noexcept -> const char * override {
        return msg;
    }

private:
    const char *msg;
};

template <typename Tp>
struct formatter;

struct format_info {
    inline static constexpr auto npos = static_cast<std::size_t>(-1);
    std::size_t position; // where is the specifier
    std::size_t consumed; // how many characters consumed
    char spec_char; // the specifier character ('s', 'd', 'u', '_')
};

template <typename... Args>
struct format_string {
public:
    // must be constructed at compile time, to ensure the format string is valid
    consteval format_string(const char *fmt);
    constexpr auto get_format() const -> std::string_view {
        return fmt_str;
    }
    constexpr auto get_index() const -> std::span<const format_info> {
        return fmt_idx;
    }

private:
    inline static constexpr auto Nm = sizeof...(Args);
    std::string_view fmt_str;            // the format string
    std::array<format_info, Nm> fmt_idx; // where are the specifiers
};

// Helper function to find next % in format string
constexpr auto find_next_percent(sv_t fmt, std::size_t start) -> std::size_t {
    for (std::size_t i = start; i < fmt.size(); ++i) {
        if (fmt[i] == '%') {
            return i;
        }
    }
    return sv_t::npos;
}

template <typename... Args>
consteval auto compile_time_format_check(sv_t fmt_str, std::span<format_info> idx) -> void {
    std::size_t pos = 0;
    std::size_t arg_idx = 0;
    
    auto check_arg = [fmt_str, &pos, &arg_idx, idx]<typename T>(const formatter<T> &) {
        // Find next non-escaped %
        while (pos < fmt_str.size()) {
            std::size_t next = find_next_percent(fmt_str, pos);
            if (next == sv_t::npos) {
                // No more specifiers
                idx[arg_idx++] = {.position = format_info::npos, .consumed = 0, .spec_char = '\0'};
                return;
            }
            
            if (next + 1 >= fmt_str.size()) {
                throw format_error{"missing specifier after '%'"};
            }
            
            if (fmt_str[next + 1] == '%') {
                // Escaped %
                pos = next + 2;
                continue;
            }
            
            // Found a real specifier
            char spec = fmt_str[next + 1];
            std::size_t consumed = formatter<T>::parse(sv_t(&fmt_str[next + 1], fmt_str.size() - next - 1));
            
            if (consumed == 0 && spec != '_') {
                throw format_error{"invalid specifier"};
            }
            
            idx[arg_idx++] = {
                .position = next,
                .consumed = (spec == '_' ? 1 : consumed),
                .spec_char = spec
            };
            
            pos = next + 1 + (spec == '_' ? 1 : consumed);
            return;
        }
        
        // Ran out of format string before finding specifier
        throw format_error{"not enough specifiers"};
    };
    
    (check_arg(formatter<Args>{}), ...);
    
    // Check for extra specifiers
    while (pos < fmt_str.size()) {
        std::size_t next = find_next_percent(fmt_str, pos);
        if (next == sv_t::npos) {
            break;
        }
        if (next + 1 >= fmt_str.size()) {
            throw format_error{"missing specifier after '%'"};
        }
        if (fmt_str[next + 1] != '%') {
            throw format_error{"too many specifiers"};
        }
        pos = next + 2;
    }
}

template <typename... Args>
consteval format_string<Args...>::format_string(const char *fmt) :
    fmt_str(fmt), fmt_idx() {
    compile_time_format_check<Args...>(fmt_str, fmt_idx);
}

// Formatter for string-like types
template <typename StrLike>
    requires(
        std::same_as<StrLike, std::string> ||      //
        std::same_as<StrLike, std::string_view> || //
        std::same_as<StrLike, char *> ||           //
        std::same_as<StrLike, const char *>        //
    )
struct formatter<StrLike> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        if (fmt.starts_with("s")) {
            return 1;
        } else if (fmt.starts_with("_")) {
            return 0; // default format
        }
        return 0;
    }
    static auto format_to(std::ostream &os, const StrLike &val, char spec) -> void {
        if (spec == 's' || spec == '_') {
            os << static_cast<sv_t>(val);
        } else {
            throw format_error{};
        }
    }
};

// Formatter for signed integer types
template <typename Int>
    requires std::signed_integral<Int>
struct formatter<Int> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        if (fmt.starts_with("d")) {
            return 1;
        } else if (fmt.starts_with("u")) {
            return 1;
        } else if (fmt.starts_with("_")) {
            return 0; // default format
        }
        return 0;
    }
    static auto format_to(std::ostream &os, const Int &val, char spec) -> void {
        if (spec == 'd' || spec == '_') {
            os << static_cast<int64_t>(val);
        } else if (spec == 'u') {
            os << static_cast<uint64_t>(val);
        } else {
            throw format_error{};
        }
    }
};

// Formatter for unsigned integer types
template <typename UInt>
    requires std::unsigned_integral<UInt>
struct formatter<UInt> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        if (fmt.starts_with("d")) {
            return 1;
        } else if (fmt.starts_with("u")) {
            return 1;
        } else if (fmt.starts_with("_")) {
            return 0; // default format
        }
        return 0;
    }
    static auto format_to(std::ostream &os, const UInt &val, char spec) -> void {
        if (spec == 'u' || spec == '_') {
            os << static_cast<uint64_t>(val);
        } else if (spec == 'd') {
            os << static_cast<int64_t>(val);
        } else {
            throw format_error{};
        }
    }
};

// Formatter for vector types
template <typename T>
struct formatter<std::vector<T>> {
    static constexpr auto parse(sv_t fmt) -> std::size_t {
        if (fmt.starts_with("_")) {
            return 0; // default format
        }
        return 0;
    }
    static auto format_to(std::ostream &os, const std::vector<T> &val, char spec) -> void {
        if (spec == '_') {
            os << '[';
            bool first = true;
            for (const auto &elem : val) {
                if (!first) {
                    os << ',';
                }
                first = false;
                // Use default formatter for the element type
                formatter<T>::format_to(os, elem, '_');
            }
            os << ']';
        } else {
            throw format_error{};
        }
    }
};

template <typename... Args>
using format_string_t = format_string<std::decay_t<Args>...>;

template <typename... Args>
inline auto printf(format_string_t<Args...> fmt, const Args &...args) -> void {
    auto fmt_str = fmt.get_format();
    auto fmt_idx = fmt.get_index();
    
    std::size_t arg_index = 0;
    std::size_t pos = 0;
    
    auto format_arg = [&](const auto &arg) {
        if (arg_index >= fmt_idx.size()) {
            return;
        }
        
        const auto &info = fmt_idx[arg_index];
        
        // Print everything before the specifier
        if (info.position != format_info::npos) {
            // Print from current position to the specifier
            while (pos < info.position) {
                if (fmt_str[pos] == '%' && pos + 1 < fmt_str.size() && fmt_str[pos + 1] == '%') {
                    std::cout << '%';
                    pos += 2;
                } else {
                    std::cout << fmt_str[pos];
                    pos++;
                }
            }
            
            // Format the argument
            using ArgType = std::decay_t<decltype(arg)>;
            formatter<ArgType>::format_to(std::cout, arg, info.spec_char);
            
            pos = info.position + 1 + info.consumed;
        }
        
        arg_index++;
    };
    
    (format_arg(args), ...);
    
    // Print the rest of the string
    while (pos < fmt_str.size()) {
        if (fmt_str[pos] == '%' && pos + 1 < fmt_str.size() && fmt_str[pos + 1] == '%') {
            std::cout << '%';
            pos += 2;
        } else {
            std::cout << fmt_str[pos];
            pos++;
        }
    }
}

} // namespace sjtu
