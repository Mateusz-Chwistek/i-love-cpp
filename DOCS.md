# i-love-cpp - Function Reference #

**Version:** `1.1.0`

Detailed description, parameters, behaviour and examples for every function in `ilc.hpp`. 
For a quick overview of what is available, see [README.md](README.md).

Every example assumes the includes below:

```cpp
#include <iostream> // std::cout
#include <string>
#include <vector>
#include <cstdlib> // std::getenv
#include <limits> // std::numeric_limits

// Imported after the standard libraries
#include "ilc.hpp"
```

> ℹ️ **INFO** On `Windows`, if you use `windows.h`, **always** include it **before** `ilc.hpp` to avoid unwanted behaviour. The library includes it with `WIN32_LEAN_AND_MEAN` and `NOMINMAX`, and it is read only **once per source file**.

## General Utilities (`ilc::`) ##

> ℹ️ **INFO** All whitespace checks in the library use the same fixed `ASCII` set *(space, `\n`, `\r`, `\t`, `\v`, `\f`)* and **never** use the locale. Whitespace outside `ASCII`, such as a `UTF-8` no-break space, is **not** recognised.

### `split` ###

> ℹ️ **INFO** Partial standard library equivalent: `std::views::split` since `C++20`.

```cpp
std::vector<std::string> split(const std::string &text,
                               char delimiter = ' ',
                               bool allow_empty = true);
```

#### Description ####

Splits a string into tokens using a single-character delimiter.

#### Notes ####

With `allow_empty` set to **true**, every segment between delimiters becomes a token, empty ones included, so the token count is always **one more** than the number of delimiters. An empty input is one empty segment and gives *`{""}`*. With **false**, empty segments are skipped: consecutive delimiters act as a single separator, and leading or trailing delimiters are ignored.

#### Parameters ####

- `text` *(`const std::string &`)* - the string to split.
- `delimiter` *(`char`)* - the separator character *(default: space)*.
- `allow_empty` *(`bool`)* - whether empty segments are kept as tokens *(default: `true`)*.

#### Returns ####

Returns a `std::vector<std::string>` of tokens.

#### Throws ####

`std::bad_alloc` if allocation fails.

#### Example ####

```cpp
ilc::split("a,,b", ',', true); // -> {"a", "", "b"}
ilc::split(",a,", ',', true); // -> {"", "a", ""}
ilc::split("", ',', true); // -> {""}
ilc::split("   ", ' ', true); // -> {"", "", "", ""}

ilc::split("a,,b", ',', false); // -> {"a", "b"}
ilc::split("  one  two ", ' ', false); // -> {"one", "two"}
ilc::split(",", ',', false); // -> {}
ilc::split("", ',', false); // -> {}
ilc::split("   ", ' ', false); // -> {}
```

### `clamp` ###

> ℹ️ **INFO** Standard library equivalent: `std::clamp` since `C++17`.

```cpp
template <typename T>
T clamp(T value, T min_val, T max_val) noexcept;
```

#### Description ####

Restricts a numeric value to the inclusive range `[min_val, max_val]`.

#### Notes ####

`clamp` accepts only an arithmetic `T` *(including bool and char)*. With any other type the call does **not** compile.

Bounds passed in the wrong order *(`min_val` greater than `max_val`)* are accepted and swapped internally, so the order of the two does not matter. This differs from `std::clamp` *(added in `C++17`)*, where `min_val > max_val` is undefined behaviour. The smaller of the two bounds always acts as the lower one, whichever parameter it was passed in: *`clamp(-1, 10, 0)`* returns *0*, even though *0* was passed as `max_val`.

- **`NaN`** - a `NaN` value is returned unchanged. If one of the bounds is `NaN`, the value is returned unchanged, since `NaN` has no ordering and cannot form a range.
- **Infinity** - an infinite `value` is clamped to a finite bound like any other number. An infinite bound never limits the value on its side.
- **Signed zero** - `-0.0` equals `+0.0`, so the sign **never** decides whether a value gets clamped. The result keeps the sign of whatever is returned, `value` or the bound.
- **Subnormal numbers** - need no special handling and are compared like any other value.

#### Parameters ####

- `value` *(`T`)* - the value to clamp.
- `min_val` *(`T`)* - lower bound *(inclusive)*.
- `max_val` *(`T`)* - upper bound *(inclusive)*.

#### Returns ####

Returns the **lower** bound if `value` is below the range, the **upper** bound if it is above, and `value` unchanged otherwise.

#### Example ####

```cpp
ilc::clamp(15, 0, 10); // -> 10
ilc::clamp(-3, 0, 10); // -> 0
ilc::clamp(5, 0, 10); // -> 5
ilc::clamp(5, 10, 0); // -> 5 (bounds swapped internally)

const double inf = std::numeric_limits<double>::infinity();
const double nan = std::numeric_limits<double>::quiet_NaN();

ilc::clamp(inf, 0.0, 10.0); // -> 10
ilc::clamp(-inf, 0.0, 10.0); // -> 0
ilc::clamp(5.0, 0.0, inf); // -> 5 (infinite bound never limits)
ilc::clamp(-1.0, inf, 0.0); // -> 0 (bounds swapped internally)
ilc::clamp(nan, 0.0, 10.0); // -> NaN (NaN value returned unchanged)
ilc::clamp(15.0, 0.0, nan); // -> 15 (NaN bound, value returned unchanged)
ilc::clamp(-0.0, 0.0, 10.0); // -> -0.0 (equal to +0.0, so inside the range)
ilc::clamp(-1.0, -0.0, 10.0); // -> -0.0 (clamped result takes the bound's sign)
```

### `isInRange` ###

> ℹ️ **INFO** No standard library equivalent.

```cpp
template <typename T>
bool isInRange(T value, T min_val, T max_val) noexcept;
```

#### Description ####

Checks whether a value lies inside the inclusive range `[min_val, max_val]`.

#### Notes ####

`isInRange` accepts only an arithmetic `T` *(including bool and char)*. With any other type the call does **not** compile.

Bounds passed in the wrong order are handled the same way as in `clamp`.

- **`NaN`** - a `NaN` value or bound always gives `false`.
- **Infinity** - an infinite bound is inclusive, so a `value` of `+Infinity` is inside the range `[0, +Infinity]` but not inside `[0, 10]`.

#### Parameters ####

- `value` *(`T`)* - the value to test.
- `min_val` *(`T`)* - lower bound *(inclusive)*.
- `max_val` *(`T`)* - upper bound *(inclusive)*.

#### Returns ####

Returns `true` when `value` is within the range, `false` otherwise.

#### Example ####

```cpp
ilc::isInRange(5, 0, 10); // -> true
ilc::isInRange(15, 0, 10); // -> false
ilc::isInRange(0, 0, 10); // -> true (inclusive)
ilc::isInRange(5, 10, 0); // -> true (bounds swapped internally)

const double inf = std::numeric_limits<double>::infinity();
const double nan = std::numeric_limits<double>::quiet_NaN();

ilc::isInRange(inf, 0.0, inf); // -> true (infinite bound is inclusive)
ilc::isInRange(inf, 0.0, 10.0); // -> false
ilc::isInRange(1e308, -inf, inf); // -> true
ilc::isInRange(5.0, inf, 0.0); // -> true (bounds swapped internally)
ilc::isInRange(nan, -inf, inf); // -> false (NaN value)
ilc::isInRange(5.0, 0.0, nan); // -> false (NaN bound)
ilc::isInRange(-0.0, 0.0, 10.0); // -> true (-0.0 equals +0.0)
```

### `trim` / `ltrim` / `rtrim` ###

> ℹ️ **INFO** No standard library equivalent.

```cpp
void trim(std::string &text) noexcept; // both ends
void ltrim(std::string &text) noexcept; // leading end only
void rtrim(std::string &text) noexcept; // trailing end only
```

#### Description ####

Remove `ASCII` whitespace from a string **in-place**.

#### Notes ####

A string made only of whitespace becomes empty.

#### Parameters ####

- `text` *(`std::string &`)* - the string to trim, modified in place.

#### Example ####

```cpp
std::string s = " \t hello \r\n";
ilc::trim(s); // s == "hello"

std::string l = "\n\t hello \t\n";
ilc::ltrim(l); // l == "hello \t\n"

std::string r = "\t hello \v\f\r\n";
ilc::rtrim(r); // r == "\t hello"

std::string m = "\t one \n two \t";
ilc::trim(m); // m == "one \n two" (inner whitespace stays)
```

### `replaceAll` ###

> ℹ️ **INFO** No standard library equivalent.

```cpp
void replaceAll(std::string &text,
                const std::string &old_substr,
                const std::string &new_substr);
```

#### Description ####

Replaces every non-overlapping occurrence of `old_substr` in `text` with `new_substr`, scanning left to right. Modifies `text` **directly**.

#### Notes ####

Each match is consumed whole and the search resumes after it, so *"aaa"* holds one *"aa"*, not two. Nothing happens when `old_substr` or `text` is empty, or when `old_substr` is not found. Both `old_substr` and `new_substr` may safely alias `text` itself.

A replacement no longer than `old_substr` is written into the text's own buffer without allocating, so it never throws.

#### Parameters ####

- `text` *(`std::string &`)* - the string to modify.
- `old_substr` *(`const std::string &`)* - the substring to search for, must be non-empty to have any effect.
- `new_substr` *(`const std::string &`)* - the replacement, may be empty to delete every match.

#### Throws ####

`std::bad_alloc` if allocation fails, or `std::length_error` if the result would exceed `std::string::max_size()`. Only a **longer** replacement allocates a new buffer, so only then can it throw.

#### Example ####

```cpp
std::string s = "one,two,three";
ilc::replaceAll(s, ",", " | "); // s == "one | two | three"

std::string a = "aaa";
ilc::replaceAll(a, "aa", "b"); // a == "ba" (first "aa" -> "b", trailing "a" left as is)

std::string b = "aaaa";
ilc::replaceAll(b, "aa", "b"); // b == "bb" (two separate matches)

std::string d = "a.b.c";
ilc::replaceAll(d, ".", ""); // d == "abc" (empty replacement deletes matches)
```

### `isNullOrEmpty` ###

> ℹ️ **INFO** No standard library equivalent.

```cpp
bool isNullOrEmpty(const std::string *text) noexcept;
bool isNullOrEmpty(const char *text) noexcept;
bool isNullOrEmpty(const char *text, std::size_t buffer_size) noexcept;
```

#### Description ####

Checks whether a string is null or empty.

#### Notes ####

- **`const std::string *`** - empty when `size()` is **0** or the first byte is `\0`, e.g. *`std::string("\0abc", 4)`*. This matches the `const char *` overload, so `&text` and `text.c_str()` give the **same** result.
- **`const char *`** - empty when the first byte is `\0`.
- **`const char *` with `buffer_size`** - also decides from the first `\0` byte, but never reads past `buffer_size` bytes, and a size of **0** counts as empty without the buffer being touched. Use it when the input may not be null-terminated at all.

#### Parameters ####

- `text` *(`const std::string *` or `const char *`)* - pointer to the string to check.
- `buffer_size` *(`std::size_t`)* - number of bytes that may be read through `text` *(third overload only)*.

#### Returns ####

Returns `true` when the pointer is null or the string is empty or starts with `\0`, `false` otherwise.

#### Example ####

```cpp
// The real use: a pointer you don't control, such as a function argument, a C API
// return or a config lookup. One check covers both null and empty.
void greet(const char *name) {
    if (ilc::isNullOrEmpty(name)) { // name may be nullptr or ""
        name = "stranger";
    }
    std::cout << "Hello, " << name << "!\n";
}

// A leading '\0' counts as empty, whatever size() says:
std::string text("\0abc", 4); // size() == 4
ilc::isNullOrEmpty(&text); // -> true
ilc::isNullOrEmpty(text.c_str()); // -> true (same result)

// Buffer overload, for input that may not be null-terminated:
char buf[3] = {'a', 'b', 'c'};
ilc::isNullOrEmpty(buf, 3); // -> false
ilc::isNullOrEmpty(buf, 0); // -> true (size 0 counts as empty)
```

### `isNullOrWhiteSpace` ###

> ℹ️ **INFO** No standard library equivalent.

```cpp
bool isNullOrWhiteSpace(const std::string *text) noexcept;
bool isNullOrWhiteSpace(const char *text) noexcept;
bool isNullOrWhiteSpace(const char *text, std::size_t buffer_size) noexcept;
```

#### Description ####

Checks whether a string is null, empty or made up only of `ASCII` whitespace.

#### Notes ####

- **`const std::string *`** - examines the bytes up to `size()`, but stops at the first `\0`, so *`std::string(" \0x", 3)`* counts as whitespace only. This matches the `const char *` overloads, so `&text` and `text.c_str()` give the **same** result.
- **`const char *`** - safe on a possibly-null pointer such as the result of `std::getenv`.
- **`const char *` with `buffer_size`** - stops at the first `\0` or after `buffer_size` bytes, whichever comes first, and never reads past a `\0`. A size of **0** counts as empty without the buffer being touched, the same as in `isNullOrEmpty`.

#### Parameters ####

- `text` *(`const std::string *` or `const char *`)* - pointer to the string to check.
- `buffer_size` *(`std::size_t`)* - number of bytes that may be read through `text` *(third overload only)*.

#### Returns ####

Returns `true` when the pointer is null or every byte examined is `ASCII` whitespace, `false` otherwise.

#### Example ####

```cpp
ilc::isNullOrWhiteSpace("   \t\n"); // -> true
ilc::isNullOrWhiteSpace("  x "); // -> false

// Checking stops at the first '\0', so the "x" after it is never looked at:
std::string text(" \0x", 3); // size() == 3
ilc::isNullOrWhiteSpace(&text); // -> true
ilc::isNullOrWhiteSpace(text.c_str()); // -> true (same result)

// getenv returns nullptr when unset, so null, empty and whitespace-only are caught in one check:
const char *home = std::getenv("HOME");
if (ilc::isNullOrWhiteSpace(home)) {
    // unset, empty, or only whitespace -> not usable
}
```

### `join` / `joinCopy` ###

> ℹ️ **INFO** Partial standard library equivalent: `std::views::join_with` since `C++23`.

```cpp
template <typename... Args>
void join(std::string &target, const std::string &separator, Args... texts);

template <typename... Args>
std::string joinCopy(const std::string &separator, const Args &...texts);
```

#### Description ####

Joins text elements with a separator, skipping empty ones.
`join` appends to an existing string, `joinCopy` builds and returns a new one.

#### Notes ####

`join` and `joinCopy` accept only elements convertible to `std::string`. With any other element the call does **not** compile.

Empty strings, `nullptr` and pointers with a `null` value are skipped. An element made purely of whitespace is joined as-is.

A bare `nullptr` literal compiles only up to `C++20`. `C++23` deletes the `std::string` constructor that takes `std::nullptr_t`, so `nullptr` no longer counts as convertible to `std::string` and the call does **not** compile. A `const char *` variable holding null is skipped in every standard.

If `target` is not empty, a separator is added before the next element, **even if** `target` already ends with one. Appending *"b"* to *"a,"* with *","* as the separator gives *"a,,b"*.

The target passed to `join` may safely appear among the elements, also as a pointer into it such as `target.c_str()`, because the elements are joined into a separate string first and appended to the target only at the end.

#### Parameters ####

- `target` *(`std::string &`)* - the string to append to, modified in place *(`join` only)*.
- `separator` *(`const std::string &`)* - the delimiter inserted between non-empty elements.
- `texts` *(`Args...`)* - the elements to join. With none supplied, nothing is appended.

#### Returns ####

`joinCopy` returns the joined string.

#### Throws ####

`std::bad_alloc` if allocation fails.

#### Example ####

```cpp
std::string out = "a";
ilc::join(out, ",", "b", "", "c"); // out == "a,b,c" (empty element skipped)

std::string joined = ilc::joinCopy(", ", "one", "two", "three");
// joined == "one, two, three"
```

## File Utilities (`ilc::files::`) ##

### `PathType` ###

```cpp
enum class PathType : std::uint8_t {
    NOT_FOUND,
    FILE,
    DIRECTORY,
    SYMLINK,
    JUNCTION,
    BROKEN_SYMLINK,
    SYMLINK_LOOP,
    CHAR_DEVICE,
    BLOCK_DEVICE,
    PIPE,
    SOCKET,
    OTHER,
    SYSTEM_ERROR,
    PERMISSION_ERROR
};
```

#### Description ####

Describes what a path points to, or the error met while checking it. Returned by `getType`.

- `NOT_FOUND` - the path does not exist.
- `FILE` - a regular file.
- `DIRECTORY` - a directory.
- `SYMLINK` - a symbolic link.
- `JUNCTION` - a `Windows` directory junction or volume mount point.
- `BROKEN_SYMLINK` - a symbolic link whose target does not exist.
- `SYMLINK_LOOP` - a symbolic link loop was detected while resolving.
- `CHAR_DEVICE` - a character special file *(device)*.
- `BLOCK_DEVICE` - a block special file *(device)*.
- `PIPE` - a `FIFO` special file *(named pipe)*.
- `SOCKET` - a local *(`UNIX` domain)* socket.
- `OTHER` - an unknown or unsupported file type.
- `SYSTEM_ERROR` - a general system error occurred during the check.
- `PERMISSION_ERROR` - access was denied.

#### Notes ####

- **`Windows` only** - `JUNCTION`.
- **`Linux` only** - `BLOCK_DEVICE` and `SOCKET`.

### `getType` ###

> ℹ️ **INFO** Standard library equivalent: `std::filesystem::status` / `std::filesystem::symlink_status` since `C++17`.

```cpp
PathType getType(const std::string &path, bool follow_symlink = false);
```

#### Description ####

Returns the `PathType` of a filesystem path.

#### Notes ####

**Links**

- **End of the path** - `follow_symlink` only affects a link here. With **false** *(the default)* it is reported as `SYMLINK`, or as `JUNCTION` when it is a `Windows` directory junction, without looking at its target. With **true** the target is resolved, and only then can `BROKEN_SYMLINK` be returned.
- **Earlier in the path** - always resolved, because there is no other way to reach what lies past them.
- **Loops** - a loop at the end of the path gives `SYMLINK_LOOP` only with **true**. A loop earlier in it, as in *"loop/child"*, gives it with either value.
- **Reparse points** - `follow_symlink` resolves symbolic links and directory junctions the same way. Others *(OneDrive placeholders, deduplicated or compressed files, Store app aliases)* are reported as their underlying file type.

**Names**

- **Letter case and separators** - `Windows` ignores case and accepts both `\` and `/`. `Linux` is case-sensitive and treats `\` as an ordinary character.
- **`Unicode`** - no normalisation on either platform, so a precomposed *"é"* and an *"e"* followed by a combining accent are different names.
- **`UTF-8`** - `Windows` returns `NOT_FOUND` for an invalid path. `Linux` passes the bytes to the system unchanged and never validates them.

**Paths that give `NOT_FOUND`**

- **Both platforms** - an empty string, a regular file followed by a trailing separator *(e.g. `/etc/hosts/`)*, or a path continuing below a regular file.
- **`Windows` only** - a character not allowed in names *(e.g. `|`)*, a drive that does not exist, and a `UNC` host or share that does not exist. Wildcards usually give `NOT_FOUND` too, but not always *(see below)*.

**`Windows` specifics**

- **Wildcards** - `*`, `?`, `<`, `>` and `"` in the last part of the path are matched against the directory, and the result depends on the **first** entry that matches. When that entry is a regular file or directory, or nothing matches, the result is `NOT_FOUND`. When it is a symbolic link or a junction, the result is `SYMLINK` or `JUNCTION` with **false**, and `BROKEN_SYMLINK` with **true**, so `exists` returns `true`. For example *`C:\Documents*`* matches the *"Documents and Settings"* junction and gives `JUNCTION`. Do not pass paths containing these characters.
- **Devices** - the `NUL` device *(also as `\\.\NUL`)* is `CHAR_DEVICE`.
- **Named pipes** - `\\.\pipe\name` is `PIPE`, **without** using up a connection to it. A pipe that does not exist gives `NOT_FOUND`.
- **Locked system files** - a file that cannot be opened even for its attributes, such as the paging file, is still `FILE` or `DIRECTORY`, read from its directory entry.
- **Bare drive letter** - `C:` names the **current directory** on that drive, not its root, because that is how `Windows` itself interprets such a path. `getType` follows the same reading on purpose: the answer has to describe the object that any later use of the path *(opening it, listing it, passing it to `std::filesystem`)* will reach. Use `C:\` for the root of the drive.
- **Normalisation** - a path is normalised the way every `Win32` call normalises it: trailing dots and spaces are dropped, and the `::$DATA` suffix names the default data stream, which is the file itself. So *"notepad.exe..."*, *"notepad.exe "* and *"notepad.exe::$DATA"* all report the same file as *"notepad.exe"*, just as opening any of them would reach it.

**Path length and `\0`**

- **`Windows`** - paths longer than `MAX_PATH` *(260)* work without any prefix, because they are converted to their extended form internally.
- **`Linux`** - a single name longer than the file system allows *(255 bytes on most)* gives `NOT_FOUND`, since no such name can exist. A whole path of `PATH_MAX` *(4096)* bytes or more gives `SYSTEM_ERROR`: the kernel refuses it in a single call, although such a path may still exist.
- **`\0` byte** - gives `SYSTEM_ERROR` on both platforms, even when the part before it exists, because the system would cut the path short at that byte.

> ⚠️ **WARNING** Directory permissions are read differently on each platform. On `Linux`, inspecting a path needs **search** *(execute, `x`)* permission on each parent directory. Without it the result is `PERMISSION_ERROR`. Removing only **read** *(`r`, the right to list)* does **not** cause an error, and a file inside is still reported as its real type. On `Windows`, a file whose directory denies listing is also reported correctly, since reading its attributes does not require listing the directory.

> ⚠️ **WARNING** On 32-bit `Linux`, build the whole program with `-D_FILE_OFFSET_BITS=64`, and on glibc 2.34 or newer also with `-D_TIME_BITS=64`. Without them the system cannot describe a file larger than 2 GB, a file with an inode number above 32 bits *(possible on XFS, Btrfs or NFS whatever the file size)*, or a file dated after 2038. For such a file that does exist, `getType` returns `SYSTEM_ERROR` and `exists` throws. The macros have to come before every system header in every source file, which is why `ilc.hpp` cannot set them itself. 64-bit builds are not affected.

#### Parameters ####

- `path` *(`const std::string &`)* - the filesystem path to inspect *(`UTF-8` encoded on `Windows`)*.
- `follow_symlink` *(`bool`)* - whether to resolve links to their target *(default: `false`)*.

#### Returns ####

The `PathType` of the path, or the error met while checking it.

#### Throws ####

`std::bad_alloc` if allocation fails *(`Windows` only, where the path is converted to `UTF-16`)*. Every other problem is reported as a `PathType` value.

#### Example ####

```cpp
using ilc::files::PathType;

if (ilc::files::getType("/etc/hosts") == PathType::FILE) {
    // regular file
}

// A symlink to a directory, inspected both ways:
ilc::files::getType("/link"); // -> PathType::SYMLINK (the link itself)
ilc::files::getType("/link", true); // -> PathType::DIRECTORY (its target)
```

### `exists` ###

> ℹ️ **INFO** Standard library equivalent: `std::filesystem::exists` since `C++17`.

```cpp
bool exists(const std::string &path, bool follow_symlink = false);
```

#### Description ####

Checks whether a path exists.

#### Notes ####

For a **broken** symlink *(the link is there, its target is not)* the result depends on `follow_symlink`:

- **`false`** *(default)* - checks the link itself, so returns `true`.
- **`true`** - checks the target, so returns `false`.

Neither case throws.

#### Parameters ####

- `path` *(`const std::string &`)* - the filesystem path to check.
- `follow_symlink` *(`bool`)* - whether the check applies to the link target *(true)* or to the link itself *(false, the default)*.

#### Returns ####

Returns `true` when the path exists and `false` when it is not found. Every **non-error** type other than `NOT_FOUND` and `BROKEN_SYMLINK` counts as existing, including pipes, sockets and devices. The error states `PERMISSION_ERROR`, `SYMLINK_LOOP` and `SYSTEM_ERROR` return no value at all, they throw *(see below)*.

#### Throws ####

`std::system_error` *(derived from `std::runtime_error`)* when the check itself could not be completed. Its `code()` tells the cause apart:

- `std::errc::permission_denied` - access was denied.
- `std::errc::too_many_symbolic_link_levels` - a symlink loop **met while resolving**.
- `std::errc::io_error` - any other system error.

The message carries the path and the reason. A plain absence is never an error and returns `false`. Like any function that builds a string, `exists` can also throw `std::bad_alloc` if allocation fails.

A loop in the link at the end of the path surfaces only with `follow_symlink = true`. With `false` the question is about the link itself, which exists, so *`exists(loop, false)`* returns `true` while *`exists(loop, true)`* throws. A loop earlier in the path throws with either value, so *`exists("loop/child", false)`* throws too.

#### Example ####

```cpp
if (ilc::files::exists("/tmp")) {
    // path is present
}

// Broken symlink: the link is there, the target is gone.
ilc::files::exists("/broken_link"); // -> true (the link exists)
ilc::files::exists("/broken_link", true); // -> false (the target does not)

// Error handling: "not found" returns false, a failed check throws
try {
    if (!ilc::files::exists("/root/secret.txt")) {
        std::cout << "No such file\n";
    }
} catch (const std::system_error &error) {
    if (error.code() == std::errc::permission_denied) {
        std::cout << "Access denied\n";
    } else {
        std::cout << error.what() << '\n'; // path and reason
    }
}
```
