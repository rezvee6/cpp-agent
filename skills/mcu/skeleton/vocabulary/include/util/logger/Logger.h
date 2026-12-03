// Licence header: replace with your project's header.
#pragma once

/**
 * \file
 * Stand-in for the logger role: printf-style, with the component as the first argument.
 * The call shape follows Eclipse OpenBSW's logger. The host back end writes to standard error
 * and counts messages per level, so tests can check that an error was logged exactly once.
 */

#include <etl/array.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace util::logger
{
enum class Level : uint8_t
{
    DEBUG,
    INFO,
    WARN,
    ERROR,
    CRITICAL
};

/// Identifies the module a message comes from. Define one per module.
struct Component
{
    char const* name;
};

class Logger
{
public:
    template<typename... Args>
    static void debug(Component const& component, char const* const format, Args const... args)
    {
        write(component, Level::DEBUG, format, args...);
    }

    template<typename... Args>
    static void info(Component const& component, char const* const format, Args const... args)
    {
        write(component, Level::INFO, format, args...);
    }

    template<typename... Args>
    static void warn(Component const& component, char const* const format, Args const... args)
    {
        write(component, Level::WARN, format, args...);
    }

    template<typename... Args>
    static void error(Component const& component, char const* const format, Args const... args)
    {
        write(component, Level::ERROR, format, args...);
    }

    template<typename... Args>
    static void critical(Component const& component, char const* const format, Args const... args)
    {
        write(component, Level::CRITICAL, format, args...);
    }

private:
    static constexpr size_t LINE_LENGTH = 160U;

    template<typename... Args>
    static void write(
        Component const& component,
        Level const level,
        char const* const format,
        Args const... args)
    {
        ::etl::array<char, LINE_LENGTH> line{};
        if constexpr (sizeof...(Args) == 0U)
        {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg,cert-err33-c): fixed format
            (void)snprintf(line.data(), line.size(), "%s", format);
        }
        else
        {
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg,cert-err33-c): printf-style API
            (void)snprintf(line.data(), line.size(), format, args...);
        }
        output(component, level, line.data());
    }

    static void output(Component const& component, Level level, char const* line);
};

namespace host
{
/// Number of messages written at \p level since the last reset.
uint32_t count(Level level);

void reset();

} // namespace host
} // namespace util::logger
