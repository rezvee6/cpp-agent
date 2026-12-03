// Licence header: replace with your project's header.
#include "util/logger/Logger.h"

#include <etl/array.h>

#include <cstdio>

namespace util::logger
{
namespace
{
constexpr size_t LEVEL_COUNT = 5U;

using LevelCounts = ::etl::array<uint32_t, LEVEL_COUNT>;

LevelCounts& counts()
{
    static LevelCounts instance{};
    return instance;
}

char const* levelName(Level const level)
{
    static ::etl::array<char const*, LEVEL_COUNT> const NAMES{
        {"DEBUG", "INFO", "WARN", "ERROR", "CRITICAL"}};
    return NAMES[static_cast<size_t>(level)];
}

} // namespace

void Logger::output(Component const& component, Level const level, char const* const line)
{
    ++counts()[static_cast<size_t>(level)];
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg,cert-err33-c): host back end only
    (void)fprintf(stderr, "%s %s: %s\n", levelName(level), component.name, line);
}

namespace host
{
uint32_t count(Level const level) { return counts()[static_cast<size_t>(level)]; }

void reset() { counts().fill(0U); }

} // namespace host
} // namespace util::logger
