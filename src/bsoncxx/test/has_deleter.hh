// Copyright 2009-present MongoDB, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <bsoncxx/private/macros.hh>

namespace bsoncxx {
namespace test {

template <typename Deleter, typename T>
bool has_deleter(T const& value) {
#if BSONCXX_PRIVATE_NO_RTTI()
    // No RTTI: can detect a deleter is present, but cannot query its type.
    return static_cast<bool>(value.get_deleter());
#else
    return value.get_deleter().template target<Deleter>() != nullptr;
#endif
}

template <typename T, typename Deleter>
bool has_deleter(T const& value, Deleter expected) {
#if BSONCXX_PRIVATE_NO_RTTI()
    // No RTTI: can detect a deleter is present, but cannot query its type.
    (void)expected;
    return static_cast<bool>(value.get_deleter());
#else
    auto const target = value.get_deleter().template target<Deleter>();
    return target && *target == expected;
#endif
}

} // namespace test
} // namespace bsoncxx
