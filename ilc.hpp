// i-love-cpp (ilc) - https://github.com/Mateusz-Chwistek/i-love-cpp
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Mateusz-Chwistek
//
// Version: 1.1.0
// Full docs: https://github.com/Mateusz-Chwistek/i-love-cpp/blob/v1.1.0/DOCS.md

#ifndef I_LOVE_CPP_HPP
#define I_LOVE_CPP_HPP

// #################### Version ####################

// Major version, raised for changes that break existing code
#define ILC_VERSION_MAJOR 1

// Minor version, raised for new features without code breaking changes
#define ILC_VERSION_MINOR 1

// Patch version, raised for fixes only
#define ILC_VERSION_PATCH 0

// Single number for easy comparison, e.g. #if ILC_VERSION >= 10100
#define ILC_VERSION                                                            \
    (ILC_VERSION_MAJOR * 10000 + ILC_VERSION_MINOR * 100 + ILC_VERSION_PATCH)

// #################### Platform ####################

#if defined(_WIN32) || defined(_WIN64)
// Selects the Windows implementation of the file functions
#define ILC_OS_WINDOWS 1
#elif defined(__linux__)
// Selects the Linux implementation of the file functions
#define ILC_OS_LINUX 1
#else
#error "Unsupported platform error. i-love-cpp supports Linux and Windows only"
#endif

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#ifdef ILC_OS_WINDOWS
/* Leaves rarely used parts out of windows.h. Removed after the include, unless
    the user set it */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
// Marks WIN32_LEAN_AND_MEAN as set here, so it is removed after the include
#define ILC_UNDEF_WIN32_LEAN_AND_MEAN
#endif

/* Stops windows.h from defining the min and max macros, which break std::min
    and std::max. Removed after the include, unless the user set it */
#ifndef NOMINMAX
#define NOMINMAX
// Marks NOMINMAX as set here, so it is removed after the include
#define ILC_UNDEF_NOMINMAX
#endif

#include <windows.h>

#ifdef ILC_UNDEF_WIN32_LEAN_AND_MEAN
#undef WIN32_LEAN_AND_MEAN
#undef ILC_UNDEF_WIN32_LEAN_AND_MEAN
#endif

#ifdef ILC_UNDEF_NOMINMAX
#undef NOMINMAX
#undef ILC_UNDEF_NOMINMAX
#endif

// std::unique_ptr, which only the Windows file functions use
#include <memory>
#endif

namespace ilc {

// #############################################################
// #                   HELPERS                                 #
// #############################################################
namespace details {

/**
 * @brief Constraint that limits a template to arithmetic types, including bool
 *        and char.
 *
 * @tparam T Type to check.
 */
template <typename T>
using EnableIfArithmetic =
    typename std::enable_if<std::is_arithmetic<T>::value, int>::type;

/**
 * @brief Compile-time check whether every type in a pack converts to
 *        std::string.
 *
 * @tparam Args Types to check.
 */
template <typename... Args> struct AllConvertibleToString;

/**
 * @brief Matches the empty pack, which is always true and ends the recursion.
 */
template <> struct AllConvertibleToString<> : std::true_type {};

/**
 * @brief Matches a non-empty pack. Checks its first type and passes the rest
 *        on to the next step.
 *
 * @tparam First Type checked in this step.
 * @tparam Rest Remaining types.
 */
template <typename First, typename... Rest>
struct AllConvertibleToString<First, Rest...>
    : std::integral_constant<
          bool, std::is_convertible<typename std::decay<First>::type,
                                    std::string>::value &&
                    AllConvertibleToString<Rest...>::value> {};

/**
 * @brief Constraint that limits a template to arguments that convert to
 *        std::string.
 *
 * @tparam Args Types to check.
 */
template <typename... Args>
using EnableIfConvertibleToString =
    typename std::enable_if<AllConvertibleToString<Args...>::value, int>::type;

/**
 * @brief Swaps two bounds when they are in the wrong order.
 *
 * @tparam T Arithmetic type of the bounds.
 * @param min_val Lower bound, holds the smaller value afterwards.
 * @param max_val Upper bound, holds the larger value afterwards.
 */
template <typename T, EnableIfArithmetic<T> = 0>
inline void fixMinMax(T &min_val, T &max_val) noexcept {
    if (max_val < min_val) {
        std::swap(min_val, max_val);
    }
}

/**
 * @brief Checks whether a floating-point value is NaN.
 *
 * @tparam T Floating-point type.
 * @param value Value to check.
 * @return True if @p value is NaN, otherwise false.
 */
template <typename T>
inline typename std::enable_if<std::is_floating_point<T>::value, bool>::type
isNan(T value) noexcept {
    return std::isnan(value);
}

/**
 * @brief Reports a non-floating-point value as not NaN.
 *
 * @tparam T Arithmetic type that is not floating-point.
 * @param value Value to check, unused.
 * @return Always false.
 */
template <typename T>
inline typename std::enable_if<std::is_arithmetic<T>::value &&
                                   !std::is_floating_point<T>::value,
                               bool>::type
isNan(T value) noexcept {
    (void)value;
    return false;
}

/**
 * @brief Checks whether a character is ASCII whitespace:
 *        space, \\n, \\r, \\t, \\v or \\f.
 *
 * @param character Character to check.
 * @return True if @p character is ASCII whitespace, otherwise false.
 */
inline bool isAsciiSpace(char character) noexcept {
    return character == ' ' || character == '\n' || character == '\r' ||
           character == '\t' || character == '\v' || character == '\f';
}

/**
 * @brief Appends one text element to @p result, preceded by the separator
 *        only when @p result already holds something.
 *
 * @param separator Delimiter inserted before the element.
 * @param result String to append to.
 * @param text Text element to append.
 */
inline void joinImplAppend(const std::string &separator, std::string &result,
                           const std::string &text) {
    if (!text.empty()) {
        if (!result.empty()) {
            result += separator;
        }
        result += text;
    }
}

/**
 * @brief Appends one C string element like the std::string overload, but
 *        skips a null pointer.
 *
 * @param separator Delimiter inserted before the element.
 * @param result String to append to.
 * @param text Text element to append, may be null.
 */
inline void joinImplAppend(const std::string &separator, std::string &result,
                           const char *text) {
    if (text != nullptr) {
        joinImplAppend(separator, result, std::string(text));
    }
}

/**
 * @brief Ends the join recursion when no elements are left to append.
 *
 * @param separator Unused.
 * @param result Unused.
 */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
inline void joinImpl(const std::string &separator,
                     const std::string &result) noexcept {
    // Silences -Wunused-parameter
    (void)separator;
    (void)result;
}

/**
 * @brief Appends one element to @p result and recurses into the remaining
 *        ones. Empty elements and null pointers are skipped.
 *
 * @tparam Text Type of the element appended in this step.
 * @tparam Rest Types of the remaining elements.
 * @param separator Delimiter inserted between non-empty elements.
 * @param result String to append to.
 * @param text Element appended in this step.
 * @param rest Remaining elements.
 */
template <typename Text, typename... Rest>
inline void joinImpl(const std::string &separator, std::string &result,
                     const Text &text, const Rest &...rest) {
    details::joinImplAppend(separator, result, text);
    details::joinImpl(separator, result, rest...);
}

/**
 * @brief Finds the first occurrence of a byte sequence inside another one.
 *
 * @param haystack Buffer to search in.
 * @param haystack_len Number of bytes in @p haystack.
 * @param needle Byte sequence to look for, must be non-empty.
 * @param needle_len Number of bytes in @p needle.
 * @return Pointer to the first match inside @p haystack, or nullptr when there
 * is none.
 */
inline const char *memFind(const char *haystack, std::size_t haystack_len,
                           const char *needle,
                           std::size_t needle_len) noexcept {
    if (needle_len > haystack_len) {
        return nullptr;
    }

    // Past this point a match can no longer fit in what is left of haystack
    const char *const end = haystack + haystack_len - needle_len + 1;
    const char *pos = haystack;

    while (pos < end) {
        pos = static_cast<const char *>(
            std::memchr(pos, needle[0], static_cast<std::size_t>(end - pos)));

        if (pos == nullptr) {
            return nullptr;
        }
        if (std::memcmp(pos, needle, needle_len) == 0) {
            return pos;
        }
        ++pos;
    }

    return nullptr;
}

/**
 * @brief Counts non-overlapping occurrences of a pattern in a text.
 *
 * @param text Text to scan.
 * @param pattern Pattern to count, must be non-empty.
 * @param first_match_out Optional output for the first occurrence, set to
 * nullptr when there is none. Pass nullptr to ignore it.
 * @return Number of non-overlapping occurrences.
 */
inline std::size_t
countOccurrences(const std::string &text, const std::string &pattern,
                 const char **first_match_out = nullptr) noexcept {
    const char *const end = text.data() + text.size();
    const char *scan =
        memFind(text.data(), text.size(), pattern.data(), pattern.size());

    if (first_match_out != nullptr) {
        *first_match_out = scan;
    }

    std::size_t occurrences = 0;

    while (scan != nullptr) {
        occurrences++;
        /* Moves past the whole match before searching again, so "aa" in
            "aaa" counts once, not twice */
        scan += pattern.size();
        scan = memFind(scan, static_cast<std::size_t>(end - scan),
                       pattern.data(), pattern.size());
    }

    return occurrences;
}

/**
 * @brief Computes the size to reserve for a replacement.
 *
 * @param base_length Length of the text before the replacement.
 * @param occurrences Number of replacements, must not be zero.
 * @param delta Bytes each replacement adds.
 * @return Size to reserve, at most std::string().max_size().
 */
inline std::size_t cappedReserveSize(std::size_t base_length,
                                     std::size_t occurrences,
                                     std::size_t delta) noexcept {
    const std::size_t max_size = std::string().max_size();

    if (delta > (max_size - base_length) / occurrences) {
        return max_size;
    }

    return base_length + (occurrences * delta);
}

/**
 * @brief Replaces every occurrence of a substring with one of the same length,
 *        without allocating.
 *
 * @param text Text to modify in place, must be non-empty.
 * @param old_substr Substring to replace, must be non-empty.
 * @param new_substr Replacement, the same length as @p old_substr.
 */
inline void replaceSameLength(std::string &text, const std::string &old_substr,
                              const std::string &new_substr) noexcept {
    /* &text[0] instead of text.data(), which only returns a writable pointer
        from C++17 on */
    char *const data = &text[0]; // NOLINT(readability-container-data-pointer)
    const std::size_t length = text.size();
    const std::size_t sub_len = old_substr.size();

    std::size_t start_pos = 0;
    const char *found = nullptr;

    while ((found = memFind(data + start_pos, length - start_pos,
                            old_substr.data(), sub_len)) != nullptr) {
        const std::size_t match_pos = static_cast<std::size_t>(found - data);
        /* std::char_traits::move instead of copy, because new_substr may be
            the text itself, e.g. replaceAll(text, text, text). The source
            and the destination are then the same memory, and only move
            allows that */
        std::char_traits<char>::move(data + match_pos, new_substr.data(),
                                     sub_len);
        start_pos = match_pos + sub_len;
    }
}

/**
 * @brief Builds a copy of a text with every occurrence of a substring replaced.
 *
 * @param text Source text.
 * @param old_substr Substring to replace, must be non-empty.
 * @param new_substr Replacement substring.
 * @param reserve_size Expected length of the result, reserved up front.
 * @param first_match First occurrence of @p old_substr inside @p text, must
 * not be null.
 * @return New string with all occurrences replaced.
 * @throw std::length_error When the result would be longer than
 * std::string().max_size().
 */
// NOLINTBEGIN(bugprone-easily-swappable-parameters)
inline std::string buildReplaced(const std::string &text,
                                 const std::string &old_substr,
                                 const std::string &new_substr,
                                 std::size_t reserve_size,
                                 const char *first_match) {
    // NOLINTEND(bugprone-easily-swappable-parameters)
    const char *const data = text.data();
    const std::size_t length = text.size();
    const std::size_t old_sub_len = old_substr.size();

    std::string result;
    result.reserve(reserve_size);

    std::size_t start_pos = 0;
    const char *found = first_match;

    while (found != nullptr) {
        const std::size_t match_pos = static_cast<std::size_t>(found - data);
        result.append(text, start_pos, match_pos - start_pos);
        result.append(new_substr);
        start_pos = match_pos + old_sub_len;

        found = memFind(data + start_pos, length - start_pos, old_substr.data(),
                        old_sub_len);
    }

    result.append(text, start_pos, std::string::npos);

    return result;
}

/**
 * @brief Replaces every occurrence of a substring with a shorter one, in place
 *        and without allocating.
 *
 * @param text Text to modify.
 * @param old_substr Substring to replace, must be non-empty.
 * @param new_substr Replacement, shorter than @p old_substr.
 * @param first_match First occurrence of @p old_substr inside @p text, must
 * not be null.
 */
inline void replaceShorter(std::string &text, const std::string &old_substr,
                           const std::string &new_substr,
                           const char *first_match) noexcept {
    /* &text[0] instead of text.data(), which only returns a writable pointer
        from C++17 on */
    char *const data = &text[0]; // NOLINT(readability-container-data-pointer)
    const std::size_t length = text.size();
    const std::size_t old_sub_len = old_substr.size();
    const std::size_t new_sub_len = new_substr.size();

    /* The replacement is shorter, so write_pos never passes read_pos and the
        bytes still to be searched are never overwritten */
    std::size_t read_pos = 0;
    std::size_t write_pos = 0;
    const char *found = first_match;

    while (found != nullptr) {
        const std::size_t match_pos = static_cast<std::size_t>(found - data);
        std::char_traits<char>::move(data + write_pos, data + read_pos,
                                     match_pos - read_pos);
        write_pos += match_pos - read_pos;
        std::char_traits<char>::move(data + write_pos, new_substr.data(),
                                     new_sub_len);
        write_pos += new_sub_len;
        read_pos = match_pos + old_sub_len;

        found = memFind(data + read_pos, length - read_pos, old_substr.data(),
                        old_sub_len);
    }

    // Shifts left the text after the last match, right after the replacement
    std::char_traits<char>::move(data + write_pos, data + read_pos,
                                 length - read_pos);
    write_pos += length - read_pos;
    // Cuts off the old bytes left over at the end of the buffer
    text.resize(write_pos);
}

#ifdef ILC_OS_WINDOWS
/**
 * @brief Converts a UTF-8 string to a UTF-16 wide string.
 *
 * @param str Source string in UTF-8.
 * @return Converted string, or an empty one when @p str is empty or not valid
 * UTF-8.
 */
inline std::wstring toWideString(const std::string &str) {
    if (str.empty()) {
        return {};
    }

    int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, str.data(),
                                   static_cast<int>(str.size()), nullptr, 0);

    if (size < 1) {
        return {};
    }

    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, str.data(),
                        static_cast<int>(str.size()), &result[0], size);

    return result;
}

/**
 * @brief Converts a UTF-16 wide string to a UTF-8 string.
 *
 * @param wstr Source string in UTF-16.
 * @return Converted string, or an empty one when @p wstr is empty or not valid
 * UTF-16, e.g. holds an unpaired surrogate.
 */
inline std::string toUtf8String(const std::wstring &wstr) {
    if (wstr.empty()) {
        return {};
    }

    int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wstr.data(),
                                   static_cast<int>(wstr.size()), nullptr, 0,
                                   nullptr, nullptr);

    if (size < 1) {
        return {};
    }

    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wstr.data(),
                        static_cast<int>(wstr.size()), &result[0], size,
                        nullptr, nullptr);

    return result;
}

/**
 * @brief Converts a path to the absolute, extended-length form that Win32
 *        accepts past MAX_PATH.
 *
 * @param path Path to convert, in UTF-16.
 * @return Normalized absolute path with a \\?\ or \\?\UNC\ prefix, or an
 * empty string when the path cannot be normalized.
 */
inline std::wstring toExtendedPath(const std::wstring &path) {
    /* Resolves relative paths, "." and "..", "/" and trailing dots and
        spaces now, because Windows skips that once the \\?\ prefix below
        is added */
    const DWORD required_size =
        GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);

    if (required_size == 0) {
        return {};
    }

    std::wstring full_path(required_size, L'\0');
    const DWORD length =
        GetFullPathNameW(path.c_str(), required_size, &full_path[0], nullptr);

    // A result that no longer fits means the working directory changed
    if (length == 0 || length >= required_size) {
        return {};
    }

    full_path.resize(length);

    // The \\?\ prefix lets Windows accept paths longer than 260 characters
    static const std::wstring long_path_prefix = L"\\\\?\\";
    static const std::wstring unc_path_prefix = L"\\\\?\\UNC\\";
    static const std::wstring device_prefix = L"\\\\.\\";

    if (full_path.size() >= 3 && full_path[1] == L':' &&
        full_path[2] == L'\\') {
        return long_path_prefix + full_path;
    }

    /* A network path such as \\server\share. Device paths (\\.\) and paths
        that already have \\?\ also start with \\, so they are left out */
    const bool is_unc_path = full_path.compare(0, 2, L"\\\\") == 0 &&
                             full_path.compare(0, 4, device_prefix) != 0 &&
                             full_path.compare(0, 4, long_path_prefix) != 0;

    if (is_unc_path) {
        return unc_path_prefix + full_path.substr(2);
    }

    return full_path;
}

/**
 * @brief Resolves a symlink, junction or other reparse point to its target
 *        path, stripped of extended-length prefixes.
 *
 * @param path Path to resolve, in UTF-8.
 * @param error_out Optional output for the Win32 error, set to ERROR_SUCCESS
 * when the path resolves. Pass nullptr to ignore it.
 * @return Resolved path in UTF-8, or an empty string on failure.
 */
inline std::string getResolvedTargetPath(const std::string &path,
                                         DWORD *error_out = nullptr) {
    DWORD discarded_error = ERROR_SUCCESS;
    if (error_out == nullptr) {
        error_out = &discarded_error;
    }
    *error_out = ERROR_SUCCESS;

    const std::wstring wide_path = details::toWideString(path);

    const HANDLE raw_handle = CreateFileW(
        wide_path.c_str(), 0,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);

    if (raw_handle == INVALID_HANDLE_VALUE) {
        *error_out = GetLastError();
        return {};
    }

    /* Closes the handle on every return below. An invalid handle never gets
        here, so CloseHandle is never called with it */
    std::unique_ptr<void, decltype(&CloseHandle)> handle(raw_handle,
                                                         CloseHandle);

    const DWORD required_size = GetFinalPathNameByHandleW(
        handle.get(), nullptr, 0, FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);

    if (required_size == 0) {
        *error_out = GetLastError();
        return {};
    }

    std::vector<WCHAR> buffer(required_size + 1, L'\0');

    const DWORD actual_size = GetFinalPathNameByHandleW(
        handle.get(), buffer.data(), static_cast<DWORD>(buffer.size()),
        FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);

    if (actual_size == 0) {
        *error_out = GetLastError();
        return {};
    }

    // A result that no longer fits means the path grew between the two calls
    if (actual_size >= buffer.size()) {
        *error_out = ERROR_INSUFFICIENT_BUFFER;
        return {};
    }

    std::wstring resolved_path(buffer.data(), actual_size);

    /* Strip extended-length prefixes so the path works with _stat64.
        "\\?\UNC\server\share\..." -> "\\server\share\..."
        "\\?\C:\..." -> "C:\..." */
    static const std::wstring unc_path_prefix = L"\\\\?\\UNC\\";
    static const std::wstring long_path_prefix = L"\\\\?\\";

    if (resolved_path.compare(0, unc_path_prefix.size(), unc_path_prefix) ==
        0) {
        resolved_path = L"\\\\" + resolved_path.substr(unc_path_prefix.size());
    } else if (resolved_path.compare(0, long_path_prefix.size(),
                                     long_path_prefix) == 0) {
        resolved_path.erase(0, long_path_prefix.size());
    }

    return toUtf8String(resolved_path);
}
#endif

} // namespace details

// #############################################################
// #                   GENERAL UTILITIES                       #
// #############################################################

/**
 * @brief Splits a string into tokens by a single-character delimiter.
 *
 * @param text String to split.
 * @param delimiter Character the text is separated by.
 * @param allow_empty If true, empty tokens between delimiters are kept,
 * otherwise they are skipped.
 * @return Tokens in the order they appear in @p text.
 */
inline std::vector<std::string>
split(const std::string &text, char delimiter = ' ', bool allow_empty = true) {
    const std::size_t text_length = text.size();
    if (text_length < 1) {
        if (allow_empty) {
            return {""};
        }
        return {};
    }

    const char *const data = text.data();
    const char *const end = data + text_length;

    std::vector<std::string> result;
    if (text_length <= 4096) {
        /* Guesses an average token length of 7 letters, a number picked
            arbitrarily. The +1 keeps a short text, e.g. 5 / 7 = 0, from
            reserving nothing */
        result.reserve((text_length / 7) + 1);
    } else if (allow_empty) {
        result.reserve(static_cast<std::size_t>(
                           std::count(text.begin(), text.end(), delimiter)) +
                       1);
    } else {
        /* A text of only delimiters gives only empty tokens, which are
            skipped. Counting delimiters would reserve a slot for each and
            return an empty vector, so the tokens are counted instead */
        std::size_t token_count = data[0] != delimiter ? 1 : 0;
        for (std::size_t index = 1; index < text_length; ++index) {
            // Bitwise & keeps the loop free of branches, so it vectorizes
            token_count +=
                static_cast<std::size_t>(data[index] != delimiter) &
                static_cast<std::size_t>(data[index - 1] == delimiter);
        }
        result.reserve(token_count);
    }

    if (allow_empty) {
        const char *segment = data;
        while (true) {
            // segment never moves past end, so end - segment fits in size_t
            const char *hit = static_cast<const char *>(std::memchr(
                segment, delimiter, static_cast<std::size_t>(end - segment)));

            if (hit == nullptr) {
                /* No delimiter is left, so the rest of the text is the last
                    token */
                result.emplace_back(segment, end);
                break;
            }

            // Kept even when empty (hit == segment)
            result.emplace_back(segment, hit);
            segment = hit + 1;
        }
    } else {
        const char *segment = data;
        const char *hit = nullptr;

        while ((hit = static_cast<const char *>(std::memchr(
                    segment, delimiter,
                    static_cast<std::size_t>(end - segment)))) != nullptr) {

            // Skip empty token (hit == segment), e.g. for ",a", "a,", "a,,b"
            if (hit > segment) {
                result.emplace_back(segment, hit);
            }
            segment = hit + 1;
        }

        // The last token is kept only when non-empty, e.g. not for "a,"
        if (segment < end) {
            result.emplace_back(segment, end);
        }
    }

    result.shrink_to_fit();
    return result;
}

/**
 * @brief Clamps a value to the inclusive range [@p min_val, @p max_val].
 *
 * Bounds in the wrong order are swapped first. A NaN bound gives @p value back
 * unchanged.
 *
 * @tparam T Arithmetic type.
 * @param value Value to clamp.
 * @param min_val Lower bound, inclusive.
 * @param max_val Upper bound, inclusive.
 * @return @p value restricted to the range.
 */
template <typename T, details::EnableIfArithmetic<T> = 0>
inline T clamp(T value, T min_val, T max_val) noexcept {
    /* Every comparison with NaN is false, so a NaN bound cannot be swapped
        or compared. Returning value unchanged gives the same result whichever
        bound is NaN */
    if (details::isNan(min_val) || details::isNan(max_val)) {
        return value;
    }

    details::fixMinMax(min_val, max_val);

    if (value < min_val) {
        return min_val;
    }
    if (value > max_val) {
        return max_val;
    }

    return value;
}

/**
 * @brief Checks whether a value is within the inclusive range [@p min_val,
 *        @p max_val].
 *
 * Bounds in the wrong order are swapped first. A NaN value or bound gives
 * false.
 *
 * @tparam T Arithmetic type.
 * @param value Value to check.
 * @param min_val Lower bound, inclusive.
 * @param max_val Upper bound, inclusive.
 * @return True if @p value is in the range, otherwise false.
 */
template <typename T, details::EnableIfArithmetic<T> = 0>
inline bool isInRange(T value, T min_val, T max_val) noexcept {
    details::fixMinMax(min_val, max_val);
    return value >= min_val && value <= max_val;
}

/**
 * @brief Removes ASCII whitespace from both ends of a string in place.
 *
 * @param text String to trim.
 */
inline void trim(std::string &text) noexcept {
    std::size_t start_index = 0;

    while (start_index < text.size() &&
           details::isAsciiSpace(text[start_index])) {
        start_index++;
    }

    std::size_t end_index = text.size();

    while (end_index > start_index &&
           details::isAsciiSpace(text[end_index - 1])) {
        end_index--;
    }

    // The end goes first, because erasing the front would shift end_index
    text.erase(end_index);
    text.erase(0, start_index);
}

/**
 * @brief Removes leading ASCII whitespace from a string in place.
 *
 * @param text String to trim.
 */
inline void ltrim(std::string &text) noexcept {

    std::size_t start_index = 0;

    while (start_index < text.size() &&
           details::isAsciiSpace(text[start_index])) {
        start_index++;
    }

    // A string made only of whitespace ends up empty
    text.erase(0, start_index);
}

/**
 * @brief Removes trailing ASCII whitespace from a string in place.
 *
 * @param text String to trim.
 */
inline void rtrim(std::string &text) noexcept {
    std::size_t end_index = text.size();

    while (end_index > 0 && details::isAsciiSpace(text[end_index - 1])) {
        end_index--;
    }

    // A string made only of whitespace ends up empty
    text.erase(end_index);
}

/**
 * @brief Replaces all non-overlapping occurrences of a substring in place,
 *        from left to right.
 *
 * @param text String to modify.
 * @param old_substr Substring to search for.
 * @param new_substr Replacement substring.
 * @throw std::length_error When the result would be longer than max_size().
 */
inline void replaceAll(std::string &text, const std::string &old_substr,
                       const std::string &new_substr) {
    if (old_substr.empty() || text.empty()) {
        return;
    }

    const std::size_t text_length = text.size();
    const std::size_t old_sub_len = old_substr.size();
    const std::size_t new_sub_len = new_substr.size();

    // A replacement of the same length is written over the old one in place
    if (old_sub_len == new_sub_len) {
        details::replaceSameLength(text, old_substr, new_substr);
        return;
    }

    // Set only for a longer replacement, which is built in a new string
    std::size_t reserve_size = 0;

    /* Both paths have to locate the first occurrence to know whether there is
        anything to do */
    const char *first_match = nullptr;

    if (text_length >= 4096 && new_sub_len > old_sub_len) {
        /* Large text path: one counting pass buys an exact capacity, which
            beats letting a long result reallocate several times while growing.
            A shorter replacement needs no capacity, so it skips the count */
        const std::size_t occurrences =
            details::countOccurrences(text, old_substr, &first_match);

        if (occurrences == 0) {
            return;
        }
        reserve_size = details::cappedReserveSize(text_length, occurrences,
                                                  new_sub_len - old_sub_len);
    } else {
        /* Small text or shorter replacement: no counting pass. A growing small
            text reserves 50% extra instead */
        first_match = details::memFind(text.data(), text_length,
                                       old_substr.data(), old_sub_len);

        if (first_match == nullptr) {
            return;
        }
        if (new_sub_len > old_sub_len) {
            reserve_size =
                details::cappedReserveSize(text_length, 1, text_length / 2);
        }
    }

    // A shorter replacement always fits in the text's own buffer
    if (new_sub_len < old_sub_len) {
        details::replaceShorter(text, old_substr, new_substr, first_match);
        return;
    }

    std::string result = details::buildReplaced(text, old_substr, new_substr,
                                                reserve_size, first_match);

    // Hands the new buffer over to text without copying it
    text.swap(result);
}

/**
 * @brief Checks whether a string is missing (null pointer) or empty.
 *
 * @param text Pointer to the string to check.
 * @return True if @p text is null, empty or starts with a NUL byte, otherwise
 * false.
 */
inline bool isNullOrEmpty(const std::string *text) noexcept {
    return text == nullptr || text->empty() || (*text)[0] == '\0';
}

/**
 * @brief Checks whether a C string is missing (null pointer) or empty.
 *
 * @param text Pointer to the null-terminated string to check.
 * @return True if @p text is null or empty, otherwise false.
 */
inline bool isNullOrEmpty(const char *text) noexcept {
    return text == nullptr || text[0] == '\0';
}

/**
 * @brief Checks whether a C string is missing (null pointer) or empty, without
 *        reading past @p buffer_size bytes.
 *
 * @param text Pointer to the string to check, a terminator is not required.
 * @param buffer_size Number of bytes that can be read through @p text.
 * @return True if @p text is null or empty, or @p buffer_size is zero,
 * otherwise false.
 */
inline bool isNullOrEmpty(const char *text, std::size_t buffer_size) noexcept {
    return text == nullptr || buffer_size < 1 || text[0] == '\0';
}

/**
 * @brief Checks whether a string is missing (null pointer), empty or only ASCII
 *        whitespace.
 * @param text Pointer to the string to check.
 * @return True if @p text is null or every byte before the first NUL byte is
 * ASCII whitespace, otherwise false.
 */
inline bool isNullOrWhiteSpace(const std::string *text) noexcept {
    if (text == nullptr) {
        return true;
    }

    const std::string::const_iterator end =
        std::find(text->begin(), text->end(), '\0');

    return std::all_of(text->begin(), end,
                       [](char ch) { return details::isAsciiSpace(ch); });
}

/**
 * @brief Checks whether a C string is missing (null pointer), empty or only
 *        ASCII whitespace, without reading past @p buffer_size bytes.
 *
 * @param text Pointer to the string to check, a terminator is not required.
 * @param buffer_size Number of bytes that can be read through @p text.
 * @return True if @p text is null, empty or only whitespace, or @p buffer_size
 * is zero, otherwise false.
 */
inline bool isNullOrWhiteSpace(const char *text,
                               std::size_t buffer_size) noexcept {
    if (isNullOrEmpty(text, buffer_size)) {
        return true;
    }

    for (std::size_t index = 0; index < buffer_size; index++) {
        if (text[index] == '\0') {
            return true;
        }
        if (!details::isAsciiSpace(text[index])) {
            return false;
        }
    }

    return true;
}

/**
 * @brief Checks whether a C string is missing (null pointer), empty or only
 *        ASCII whitespace.
 *
 * @param text Pointer to the null-terminated string to check.
 * @return True if @p text is null, empty or only whitespace, otherwise false.
 */
inline bool isNullOrWhiteSpace(const char *text) noexcept {
    if (text == nullptr) {
        return true;
    }

    // Stops at the first non-whitespace byte instead of measuring the string
    for (; *text != '\0'; ++text) {
        if (!details::isAsciiSpace(*text)) {
            return false;
        }
    }

    return true;
}

/**
 * @brief Appends text elements to an existing string, separated by
 *        @p separator.
 *
 * Empty elements and null pointers are skipped.
 *
 * @tparam Args Types of @p texts, each convertible to std::string.
 * @param target String to append to.
 * @param separator Delimiter inserted between non-empty elements.
 * @param texts Text elements to join.
 * @throw std::invalid_argument When @p separator is the same object as
 * @p target, which is then left unchanged.
 */
template <typename... Args, details::EnableIfConvertibleToString<Args...> = 0>
inline void join(std::string &target, const std::string &separator,
                 Args... texts) {
    if (&target == &separator) {
        // The separator would grow with every element appended to target
        throw std::invalid_argument(
            "ilc::join: the separator must not be the target string itself");
    }
    details::joinImpl(separator, target, texts...);
}

/**
 * @brief Joins text elements into a new string, separated by @p separator.
 *
 * Empty elements and null pointers are skipped.
 *
 * @tparam Args Types of @p texts, each convertible to std::string.
 * @param separator Delimiter inserted between non-empty elements.
 * @param texts Text elements to join.
 * @return Joined string.
 */
template <typename... Args, details::EnableIfConvertibleToString<Args...> = 0>
inline std::string joinCopy(const std::string &separator,
                            const Args &...texts) {
    std::string result;
    details::joinImpl(separator, result, texts...);
    return result;
}

// #############################################################
// #               FILE UTILITIES                              #
// #############################################################
namespace files {

/**
 * @brief Type of a file system path, or the error that stopped the check.
 */
enum class PathType : std::uint8_t {
    NOT_FOUND,       ///< The path does not exist.
    FILE,            ///< A regular file.
    DIRECTORY,       ///< A directory.
    SYMLINK,         ///< A symbolic link.
    JUNCTION,        ///< A Windows directory junction or volume mount point.
    BROKEN_SYMLINK,  ///< A symbolic link that points to a non-existent target.
    SYMLINK_LOOP,    ///< A symbolic link loop was detected during resolution.
    CHAR_DEVICE,     ///< A character special file (device).
    BLOCK_DEVICE,    ///< A block special file (device).
    PIPE,            ///< A FIFO special file (named pipe).
    SOCKET,          ///< A local (UNIX domain) socket.
    OTHER,           ///< An unknown or unsupported file type.
    SYSTEM_ERROR,    ///< A general system error occurred during the check.
    PERMISSION_ERROR ///< Access denied (insufficient permissions).
};

#ifdef ILC_OS_WINDOWS

/**
 * @brief Detects the type of a file system path. Windows variant.
 *
 * @param path Path to check, in UTF-8.
 * @param follow_symlink If true, a symlink or junction at the end of the path
 * is resolved to its target.
 * @return Type of the path, or the error that stopped the check.
 */
inline PathType getType(const std::string &path,
                        const bool follow_symlink = false) {
    /* The system treats a NUL byte as the end of the path, so a path with one
        inside is invalid */
    if (path.find('\0') != std::string::npos) {
        return PathType::SYSTEM_ERROR;
    }

    const std::wstring input_wide = details::toWideString(path);

    // Covers both an empty path and one that is not valid UTF-8
    if (input_wide.empty()) {
        return PathType::NOT_FOUND;
    }

    /* Without the extended form every call below fails past MAX_PATH with
        ERROR_PATH_NOT_FOUND, even for a path that exists. It also turns a bare
        "X:" into the current directory on X, a form _wstat64 rejects */
    const std::wstring path_wide = details::toExtendedPath(input_wide);

    if (path_wide.empty()) {
        return PathType::SYSTEM_ERROR;
    }

    WIN32_FIND_DATAW find_data{};
    const HANDLE find_handle = FindFirstFileW(path_wide.c_str(), &find_data);
    const bool is_listed = find_handle != INVALID_HANDLE_VALUE;
    bool is_symlink = false;

    /* A loop in a link earlier in the path is reported only here. The calls
        below see the same path as one that does not exist */
    if (!is_listed && GetLastError() == ERROR_CANT_RESOLVE_FILENAME) {
        return PathType::SYMLINK_LOOP;
    }

    if (is_listed) {
        FindClose(find_handle);

        if ((find_data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
            if (find_data.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT) {
                if (!follow_symlink) {
                    return PathType::JUNCTION;
                }

                /* A junction is a directory carrying a reparse point, so
                    _wstat64 describes the junction itself instead of following
                    it. Resolving it explicitly, exactly like a symlink, is the
                    only way to reach the target */
                is_symlink = true;
            } else {
                is_symlink = (find_data.dwReserved0 == IO_REPARSE_TAG_SYMLINK);
            }
        }
    }

    if (!follow_symlink && is_symlink) {
        return PathType::SYMLINK;
    } else if (is_symlink) {
        DWORD resolve_error = ERROR_SUCCESS;
        const std::string target_path = details::getResolvedTargetPath(
            details::toUtf8String(path_wide), &resolve_error);
        if (isNullOrEmpty(&target_path)) {
            /* Windows reports a link that loops as ERROR_CANT_RESOLVE_FILENAME
                and a target it may not open as ERROR_ACCESS_DENIED, for both
                symlinks and junctions. Any other failure means the target is
                missing */
            if (resolve_error == ERROR_CANT_RESOLVE_FILENAME) {
                return PathType::SYMLINK_LOOP;
            }
            if (resolve_error == ERROR_ACCESS_DENIED) {
                return PathType::PERMISSION_ERROR;
            }

            return PathType::BROKEN_SYMLINK;
        }

        return getType(target_path, true);
    }

    struct _stat64 file_info{};
    const int stat_result = _wstat64(path_wide.c_str(), &file_info);

    if (stat_result < 0) {
        // GetFileAttributesW keeps the Win32 error that explains the failure
        if (GetFileAttributesW(path_wide.c_str()) != INVALID_FILE_ATTRIBUTES) {
            return PathType::SYSTEM_ERROR;
        }

        switch (GetLastError()) {
            case ERROR_FILE_NOT_FOUND:
            case ERROR_PATH_NOT_FOUND:
            // Wildcards and invalid characters in a name
            case ERROR_INVALID_NAME:
            // A regular file followed by a separator
            case ERROR_DIRECTORY:
            // A UNC host that does not exist
            case ERROR_BAD_NETPATH:
            // A UNC share that does not exist
            case ERROR_BAD_NET_NAME:
                return PathType::NOT_FOUND;
            case ERROR_ACCESS_DENIED:
                return PathType::PERMISSION_ERROR;
            // A named pipe, which _wstat64 cannot describe
            case ERROR_PIPE_BUSY:
                return PathType::PIPE;
            case ERROR_SHARING_VIOLATION: {
                /* Paging and dump files cannot be opened at all, not even
                    for their attributes, but the directory entry that
                    FindFirstFileW read above still describes them */
                if (!is_listed) {
                    return PathType::SYSTEM_ERROR;
                }

                const bool is_directory = (find_data.dwFileAttributes &
                                           FILE_ATTRIBUTE_DIRECTORY) != 0;
                return is_directory ? PathType::DIRECTORY : PathType::FILE;
            }
            default:
                return PathType::SYSTEM_ERROR;
        }
    }

    /* MSVC has no S_IFIFO, while the CRT names with an underscore exist in
        both MSVC and MinGW */
    switch (file_info.st_mode & _S_IFMT) {
        case _S_IFREG:
            return PathType::FILE;
        case _S_IFDIR:
            return PathType::DIRECTORY;
        case _S_IFIFO:
            return PathType::PIPE;
        case _S_IFCHR:
            return PathType::CHAR_DEVICE;
        default:
            return PathType::OTHER;
    }
}

#endif

#ifdef ILC_OS_LINUX

/**
 * @brief Detects the type of a file system path. Linux variant.
 *
 * @param path Path to check.
 * @param follow_symlink If true, a symlink at the end of the path is resolved
 * to its target.
 * @return Type of the path, or the error that stopped the check.
 */
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
inline PathType getType(const std::string &path,
                        const bool follow_symlink = false) {
    /* The system treats a NUL byte as the end of the path, so a path with one
        inside is invalid */
    if (path.find('\0') != std::string::npos) {
        return PathType::SYSTEM_ERROR;
    }

    struct stat file_info{};

    // stat() follows a link at the end of the path, lstat() reads the link
    const int stat_result = follow_symlink ? ::stat(path.c_str(), &file_info)
                                           : ::lstat(path.c_str(), &file_info);

    if (stat_result < 0) {
        // Collect stat/lstat error
        const int err = errno;
        if (err == ELOOP) {
            return PathType::SYMLINK_LOOP;
        }

        /* Below PATH_MAX, ENAMETOOLONG means a path component is too long to
            exist */
        const bool is_impossible_name =
            err == ENAMETOOLONG && path.size() < PATH_MAX;

        if (err != ENOENT && err != ENOTDIR && !is_impossible_name) {
            if (err == EACCES || err == EPERM) {
                return PathType::PERMISSION_ERROR;
            }
            return PathType::SYSTEM_ERROR;
        }

        /* With follow_symlink, ENOENT may also come from a link whose target
            is missing. Checking the path again without following the link
            tells the two apart */
        if (follow_symlink) {
            const PathType type = getType(path, false);
            if (type == PathType::SYMLINK) {
                return PathType::BROKEN_SYMLINK;
            }
            if (type == PathType::PERMISSION_ERROR ||
                type == PathType::SYSTEM_ERROR ||
                type == PathType::SYMLINK_LOOP) {
                return type;
            }
        }

        return PathType::NOT_FOUND;
    }

// S_ISLNK and S_ISSOCK came to POSIX later than the other S_IS* macros
#ifdef S_ISLNK
    if (S_ISLNK(file_info.st_mode)) {
        return PathType::SYMLINK;
    }
#endif

    if (S_ISREG(file_info.st_mode)) {
        return PathType::FILE;
    }
    if (S_ISDIR(file_info.st_mode)) {
        return PathType::DIRECTORY;
    }
    if (S_ISCHR(file_info.st_mode)) {
        return PathType::CHAR_DEVICE;
    }
    if (S_ISBLK(file_info.st_mode)) {
        return PathType::BLOCK_DEVICE;
    }
    if (S_ISFIFO(file_info.st_mode)) {
        return PathType::PIPE;
    }

#ifdef S_ISSOCK
    if (S_ISSOCK(file_info.st_mode)) {
        return PathType::SOCKET;
    }
#endif

    return PathType::OTHER;
}
#endif

/**
 * @brief Checks whether a path exists on the file system.
 *
 * @param path Path to check.
 * @param follow_symlink If true and the path is a link, checks whether its
 * target exists.
 * @return True if the path exists, false if it is not found.
 * @throw std::system_error When the check cannot be completed. The code is
 * std::errc::permission_denied for denied access,
 * std::errc::too_many_symbolic_link_levels for a link loop and
 * std::errc::io_error for any other failure, and the message names the path.
 */
inline bool exists(const std::string &path, const bool follow_symlink = false) {
    const PathType type = getType(path, follow_symlink);
    const std::string context = "Cannot check \"" + path + "\"";

    switch (type) {
        case PathType::FILE:
        case PathType::DIRECTORY:
        case PathType::SYMLINK:
        case PathType::JUNCTION:
        case PathType::CHAR_DEVICE:
        case PathType::BLOCK_DEVICE:
        case PathType::PIPE:
        case PathType::SOCKET:
        case PathType::OTHER:
            return true;
        case PathType::NOT_FOUND:
        case PathType::BROKEN_SYMLINK:
            return false;
        case PathType::PERMISSION_ERROR:
            throw std::system_error(
                std::make_error_code(std::errc::permission_denied), context);
        case PathType::SYMLINK_LOOP:
            throw std::system_error(
                std::make_error_code(std::errc::too_many_symbolic_link_levels),
                context);
        case PathType::SYSTEM_ERROR:
            throw std::system_error(std::make_error_code(std::errc::io_error),
                                    context);
    }

    // Keeps compilers from warning about a missing return
    return false;
}

} // namespace files

} // namespace ilc

// The platform macros are internal, so they do not leak into the user's code
#undef ILC_OS_WINDOWS
#undef ILC_OS_LINUX

#endif // I_LOVE_CPP_HPP
