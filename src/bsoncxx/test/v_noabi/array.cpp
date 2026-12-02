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

#include <bsoncxx/v1/array/view.hpp>

#include <algorithm>
#include <utility>

#include <bsoncxx/array/element.hpp>
#include <bsoncxx/array/value.hpp>
#include <bsoncxx/array/view.hpp>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/document/value.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/types.hpp>
#include <bsoncxx/types/bson_value/make_value.hpp>

#include <bsoncxx/private/macros.hh>

#include <bsoncxx/test/catch.hh>
#include <bsoncxx/test/has_deleter.hh>

namespace {

using namespace bsoncxx;
using bsoncxx::types::b_int32;
using bsoncxx::types::b_string;
using types::bson_value::make_value;

TEST_CASE("array element lookup with std::find", "[bsoncxx::array::view]") {
    auto val = make_value("hello");

    SECTION("empty array") {
        array::view a;
        REQUIRE(std::find(a.cbegin(), a.cend(), val) == a.cend());
    }

    SECTION("non-matching elements of other types") {
        builder::basic::array a_builder;
        a_builder.append(b_int32{1}, b_int32{2});
        auto a = a_builder.view();
        REQUIRE(std::find(a.cbegin(), a.cend(), val) == a.cend());
    }

    SECTION("non-matching utf8 elements") {
        builder::basic::array a_builder;
        a_builder.append(b_string{"yes"}, b_string{"no"});
        auto a = a_builder.view();
        REQUIRE(std::find(a.cbegin(), a.cend(), val) == a.cend());
    }

    SECTION("array with one matching element") {
        builder::basic::array a_builder;
        a_builder.append(b_string{"yes"}, b_string{"no"}, b_string{"hello"});
        auto a = a_builder.view();
        auto it = std::find(a.cbegin(), a.cend(), val);
        REQUIRE(it != a.cend());
        REQUIRE(*it == val);
    }

    SECTION("array with multiple matching elements") {
        builder::basic::array a_builder;
        a_builder.append(b_string{"yes"}, b_string{"hello"}, b_string{"hello"});
        auto a = a_builder.view();
        auto it = std::find(a.cbegin(), a.cend(), val);
        REQUIRE(it != a.cend());
        REQUIRE(*it == val);

        // Returns the first matching instance
        it++;
        it = std::find(it, a.cend(), val);
        REQUIRE(it != a.cend());
        REQUIRE(*it == val);
    }
}

TEST_CASE("v1", "[bsoncxx][v_noabi][array][element]") {
    using v1 = v1::element::view;
    using v_noabi = v_noabi::array::element;
    using bsoncxx::v_noabi::from_v1;
    using bsoncxx::v_noabi::to_v1;

    auto const owner = bsoncxx::builder::basic::make_array(1);
    auto const arr = owner.view();
    auto const e = arr[0];

    SECTION("from_v1") {
        v1 from{e};
        v_noabi const to = from;

        CHECK(to.raw() == to_v1(to).raw());
        CHECK(to.raw() == from.raw());
        CHECK(to.raw() != v1{}.raw());
    }

    SECTION("to_v1") {
        v_noabi from{e};
        v1 const to{from};

        CHECK(to.raw() == v_noabi{to}.raw()); // No from_v1().
        CHECK(to.raw() == from.raw());
        CHECK(to.raw() != v_noabi{}.raw());
    }
}

TEST_CASE("v1", "[bsoncxx][v_noabi][array][view]") {
    using v1 = v1::array::view;
    using v_noabi = v_noabi::array::view;
    using bsoncxx::v_noabi::from_v1;
    using bsoncxx::v_noabi::to_v1;

    auto const owner = bsoncxx::builder::basic::make_array(1);
    auto const arr = owner.view();

    SECTION("from_v1") {
        v1 from{arr.data()};
        v_noabi const to = from;

        CHECK(to == to_v1(to));
        CHECK(to == from);
        CHECK(to != v1{});
    }

    SECTION("to_v1") {
        v_noabi from{arr.data(), arr.size()};
        v1 const to{from};

        CHECK(to == from_v1(to));
        CHECK(to == from);
        CHECK(to != v_noabi{});
    }
}

TEST_CASE("v1", "[bsoncxx][v_noabi][array][value]") {
    using v1 = v1::array::value;
    using v_noabi = v_noabi::array::value;
    using bsoncxx::test::has_deleter;
    using bsoncxx::v_noabi::from_v1;
    using bsoncxx::v_noabi::to_v1;

    auto const expected = bsoncxx::builder::basic::make_array(1);
    bsoncxx::v1::array::view const expected_v1{expected.data()};

    auto tmp = bsoncxx::from_json(R"([1])");

    auto const bson_free_deleter = bsoncxx::from_json("[]").release().get_deleter();
    auto const uint8_t_deleter = v_noabi{{}}.release().get_deleter();
    auto const noop_deleter = &bsoncxx::v1::document::value::noop_deleter;

    REQUIRE(bson_free_deleter);
    REQUIRE(uint8_t_deleter);
    REQUIRE(noop_deleter);

    CAPTURE(bson_free_deleter);
    CAPTURE(uint8_t_deleter);
    CAPTURE(noop_deleter);

    SECTION("from_v1") {
        auto const size = tmp.size();
        auto ptr = tmp.release();
        auto const data = ptr.get();
        auto const deleter = ptr.get_deleter(); // bson_free_deleter

        REQUIRE(deleter == bson_free_deleter);

        SECTION("default") {
            bsoncxx::v1::array::view const empty;

            v1 from;

            CHECK(from.data() == empty.data());
            CHECK(from.size() == empty.size());
            CHECK(has_deleter(from, noop_deleter));

            SECTION("copy") {
                v_noabi to = from_v1(from); // noop_deleter -> uint8_t_deleter (copy)

                CHECK(to.data() != empty.data());
                CHECK(to.size() == empty.size());
                CHECK(to.view() == bsoncxx::v_noabi::array::view{});
                CHECK(to.release().get_deleter() == uint8_t_deleter);
            }

            SECTION("move") {
                v_noabi to = from_v1(std::move(from)); // noop_deleter -> uint8_t_deleter (fallback to copy)

                CHECK(from.data() == empty.data());
                CHECK(from.size() == empty.size());
                CHECK(has_deleter(from, noop_deleter));

                CHECK(to.data() != empty.data());
                CHECK(to.size() == empty.size());
                CHECK(to.view() == bsoncxx::v_noabi::array::view{});
                CHECK(to.release().get_deleter() == uint8_t_deleter);
            }
        }

        SECTION("copy") {
            v1 const from{ptr.release(), deleter};

            CHECK(from.data() == data);
            CHECK(from.size() == size);
            CHECK(has_deleter(from, bson_free_deleter));

            v_noabi to = from_v1(from); // bson_free_deleter -> uint8_t_deleter (copy)

            CHECK(from.data() == data);
            CHECK(from.size() == size);
            CHECK(has_deleter(from, bson_free_deleter));

            CHECK(to.data() != data);
            CHECK(to.size() == size);
            CHECK(to.view() == expected.view());
            CHECK(to.release().get_deleter() == uint8_t_deleter);
        }

        SECTION("move") {
            v1 from{ptr.release(), deleter};

            CHECK(from.data() == data);
            CHECK(from.size() == size);
            CHECK(has_deleter(from, bson_free_deleter));

            v_noabi to = from_v1(std::move(from));
            CHECK(to.size() == size);
            CHECK(to.view() == expected.view());

#if BSONCXX_PRIVATE_NO_RTTI()
            CHECK(from.data() == data);
            CHECK(from.size() == size);
            CHECK(has_deleter(from, bson_free_deleter));

            CHECK(to.data() != data);
            CHECK(to.release().get_deleter() == uint8_t_deleter);
#else
            CHECK(from.data() == nullptr);
            CHECK(from.size() == 0u);
            CHECK_NOFAIL(!from.get_deleter()); // Valid but unspecified state.

            CHECK(to.data() == data);
            CHECK(to.release().get_deleter() == bson_free_deleter);
#endif
        }

        SECTION("non-function-pointer deleter") {
            v1 const owner{ptr.release(), deleter};
            v1 from = owner; // bson_free_deleter -> default_deleter_type (copy)

            CHECK(from.data() != data);
            CHECK(from.size() == size);
            CHECK(has_deleter<v1::default_deleter_type>(from));

            auto const from_data = from.data();

            SECTION("copy") {
                v_noabi to = from_v1(from); // default_deleter_type -> uint8_t_deleter (copy)

                CHECK(from.data() == from_data);
                CHECK(from.size() == size);
                CHECK(has_deleter<v1::default_deleter_type>(from));

                CHECK(to.data() != from_data);
                CHECK(to.size() == size);
                CHECK(to.view() == expected.view());
                CHECK(to.release().get_deleter() == uint8_t_deleter);
            }

            SECTION("move") {
                v_noabi to = from_v1(std::move(from)); // default_deleter_type -> uint8_t_deleter (fallback to copy)

                CHECK(from.data() == from_data);
                CHECK(from.size() == size);
                CHECK(has_deleter<v1::default_deleter_type>(from));

                CHECK(to.data() != from_data);
                CHECK(to.size() == size);
                CHECK(to.view() == expected.view());
                CHECK(to.release().get_deleter() == uint8_t_deleter);
            }
        }
    }

    SECTION("to_v1") {
        auto const size = tmp.size();
        auto ptr = tmp.release();
        auto const data = ptr.get();
        REQUIRE(ptr.get_deleter() == bson_free_deleter);

        v_noabi from{std::move(ptr), size};

        SECTION("copy") {
            SECTION("cast") {
                CHECK(from.data() == data);
                CHECK(from.size() == size);

                v1 const to = static_cast<v1>(from); // bson_free_deleter -> default_deleter_type (copy)

                CHECK(from.data() == data);
                CHECK(from.size() == size);
                CHECK(from.release().get_deleter() == bson_free_deleter);

                CHECK(to.data() != data);
                CHECK(to.size() == size);
                CHECK(to.view() == expected_v1);
                CHECK(has_deleter<v1::default_deleter_type>(to));
            }

            SECTION("function") {
                CHECK(from.data() == data);
                CHECK(from.size() == size);

                v1 const to = to_v1(from); // bson_free_deleter -> uint8_t_deleter (copy)

                CHECK(from.data() == data);
                CHECK(from.size() == size);
                CHECK(from.release().get_deleter() == bson_free_deleter);

                CHECK(to.data() != data);
                CHECK(to.size() == size);
                CHECK(to.view() == expected_v1);
                CHECK(has_deleter(to, uint8_t_deleter));
            }
        }

        SECTION("move") {
            SECTION("cast") {
                CHECK(from.data() == data);
                CHECK(from.size() == size);

                v1 const to = static_cast<v1>(std::move(from)); // bson_free_deleter (move)

                CHECK(from.data() == nullptr);
                CHECK(from.size() == 0u);

                CHECK(to.data() == data);
                CHECK(to.size() == size);
                CHECK(to.view() == expected_v1);
                CHECK(has_deleter(to, bson_free_deleter));
            }

            SECTION("function") {
                CHECK(from.data() == data);
                CHECK(from.size() == size);

                v1 const to = to_v1(std::move(from)); // bson_free_deleter (move)

                CHECK(from.data() == nullptr);
                CHECK(from.size() == size);

                CHECK(to.data() == data);
                CHECK(to.size() == size);
                CHECK(to.view() == expected_v1);
                CHECK(has_deleter(to, bson_free_deleter));
            }
        }
    }
}

} // namespace
