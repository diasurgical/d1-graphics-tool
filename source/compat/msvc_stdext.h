#pragma once

// Qt 5.15 (qvector.h, qlist.h, qvarlengtharray.h) and older Qt 6 releases
// (qvarlengtharray.h) call stdext::make_checked_array_iterator, which the MSVC
// STL removed in Visual Studio 2026. Provide a pass-through replacement so
// those Qt versions still build. Force-included for MSVC builds from
// CMakeLists.txt.

#include <cstddef>

#if defined(_MSC_VER) && _MSC_VER >= 1950
namespace stdext {
template <class T>
inline T *make_checked_array_iterator(T *ptr, std::size_t, std::size_t = 0)
{
    return ptr;
}
} // namespace stdext
#endif
