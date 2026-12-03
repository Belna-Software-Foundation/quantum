#pragma once

#define Q_ALWAYS_INLINE [[gnu::always_inline]] inline
#define Q_PACKED [[gnu::packed]]
#define Q_SECTION(SectionName) [[gnu::section(SectionName)]]
#define Q_UNREACHABLE() __builtin_unreachable()

#define Q_STRINGIFY_DETAIL(Text) #Text
#define Q_STRINGIFY(Text) Q_STRINGIFY_DETAIL(Text)
