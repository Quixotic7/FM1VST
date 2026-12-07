// SPDX-License-Identifier: GPL-3.0-only
// The one piece of the C++ library Crescent's Mutable Instruments units take from outside their own code: std::sort's
// float instance (Plaits' chord bank and chiptune engine sort their notes), which libc++ declares extern and keeps in
// its compiled library (src/algorithm.cpp). The .rfm1 links no libc++, so the instance is made here as libc++ makes
// it: __sort's body below is emscripten's libc++ src/algorithm.cpp (Part of the LLVM Project, Apache-2.0 WITH
// LLVM-exception), the float instance only. The .rfm1 only (__EMSCRIPTEN__): the native core links the library, as
// the author's browser build (em++) does; the device build makes it in each unit (build.py cxx_dev_objects:
// _LIBCPP_DISABLE_EXTERN_TEMPLATE). Nothing of Crescent's is changed.
#ifdef __EMSCRIPTEN__
#include <algorithm>
#include <bit>

_LIBCPP_BEGIN_NAMESPACE_STD

template <class Comp, class RandomAccessIterator>
void __sort(RandomAccessIterator first, RandomAccessIterator last, Comp comp) {
  if (first == last) // log(0) is undefined, so don't try computing the depth
    return;

  auto depth_limit = 2 * std::__bit_log2(static_cast<size_t>(last - first));

  std::__introsort<_ClassicAlgPolicy,
                   ranges::less,
                   RandomAccessIterator,
                   __use_branchless_sort<ranges::less, RandomAccessIterator>>(first, last, ranges::less{}, depth_limit);
}

template void __sort<__less<float>&, float*>(float*, float*, __less<float>&);

_LIBCPP_END_NAMESPACE_STD
#endif
