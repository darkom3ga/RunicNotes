#include "engine.hpp"

#include <cassert>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

void expect_text(const runic::EngineText& text, const std::string& expected) {
    assert(text.text() == expected);
}

void expect_character_insert_out_of_range(
    runic::EngineText& text,
    size_t index,
    char value
) {
    const std::string before = text.text();
    bool threw = false;

    try {
        text.insert(index, value);
    } catch (const std::out_of_range&) {
        threw = true;
    }

    assert(threw);
    expect_text(text, before);
}

void expect_string_insert_out_of_range(
    runic::EngineText& text,
    size_t index,
    const std::string& value
) {
    const std::string before = text.text();
    bool threw = false;

    try {
        text.insert(index, value);
    } catch (const std::out_of_range&) {
        threw = true;
    }

    assert(threw);
    expect_text(text, before);
}

void test_empty_text_and_default_constructor() {
    runic::EngineText text;
    expect_text(text, "");

    text.insert(0, 'x');
    expect_text(text, "x");

    runic::EngineText another_text;
    expect_text(another_text, "");
}

void test_character_insert_positions() {
    runic::EngineText text("character-test");

    text.insert(0, 'b');
    expect_text(text, "b");

    text.insert(0, 'a');
    expect_text(text, "ab");

    text.insert(2, 'd');
    expect_text(text, "abd");

    text.insert(2, 'c');
    expect_text(text, "abcd");

    text.insert(2, 'X');
    expect_text(text, "abXcd");

    text.insert(2, 'Y');
    expect_text(text, "abYXcd");
}

void test_string_insert_positions() {
    runic::EngineText text("string-test");

    text.insert(0, "middle");
    expect_text(text, "middle");

    text.insert(0, "begin-");
    expect_text(text, "begin-middle");

    text.insert(6, "-inserted-");
    expect_text(text, "begin--inserted-middle");

    text.insert(text.text().size(), "-end");
    expect_text(text, "begin--inserted-middle-end");
}

void test_empty_string_insertions() {
    runic::EngineText text("empty-string-test");
    text.insert(0, "");
    expect_text(text, "");

    text.insert(0, "abc");
    text.insert(1, "");
    text.insert(text.text().size(), "");
    expect_text(text, "abc");
}

void test_embedded_null_character() {
    runic::EngineText text("null-test");
    const std::string expected("a\0b", 3);

    text.insert(0, expected);

    assert(text.text().size() == 3);
    expect_text(text, expected);
}

void test_out_of_range_character_insertions() {
    runic::EngineText text("character-range-test");
    text.insert(0, "abc");

    expect_character_insert_out_of_range(text, 4, 'x');
    expect_character_insert_out_of_range(
        text,
        std::numeric_limits<size_t>::max(),
        'x'
    );
    expect_character_insert_out_of_range(
        text,
        static_cast<size_t>(-1),
        'x'
    );
}

void test_out_of_range_string_insertions() {
    runic::EngineText text("string-range-test");
    text.insert(0, "abc");

    expect_string_insert_out_of_range(text, 4, "x");
    expect_string_insert_out_of_range(
        text,
        std::numeric_limits<size_t>::max(),
        "x"
    );

    expect_string_insert_out_of_range(
        text,
        std::numeric_limits<size_t>::max(),
        ""
    );
}

void test_invalid_string_insert_does_not_partially_modify_text() {
    runic::EngineText text("atomicity-test");
    text.insert(0, "original");

    expect_string_insert_out_of_range(text, 9, "replacement");
}

void test_instances_are_independent() {
    runic::EngineText first("first");
    runic::EngineText second("second");

    first.insert(0, "one");
    second.insert(0, "two");
    first.insert(3, "!");

    expect_text(first, "one!");
    expect_text(second, "two");
}

}  /

int main() {
    test_empty_text_and_default_constructor();
    test_character_insert_positions();
    test_string_insert_positions();
    test_empty_string_insertions();
    test_embedded_null_character();
    test_out_of_range_character_insertions();
    test_out_of_range_string_insertions();
    test_invalid_string_insert_does_not_partially_modify_text();
    test_instances_are_independent();
}
