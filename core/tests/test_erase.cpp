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

void expect_single_erase_out_of_range(
    runic::EngineText& text,
    size_t index
) {
    const std::string before = text.text();
    bool threw = false;

    try {
        text.erase(index);
    } catch (const std::out_of_range&) {
        threw = true;
    }

    assert(threw);
    expect_text(text, before);
}

void expect_range_erase_out_of_range(
    runic::EngineText& text,
    size_t index,
    size_t count
) {
    const std::string before = text.text();
    bool threw = false;

    try {
        text.erase(index, count);
    } catch (const std::out_of_range&) {
        threw = true;
    }

    assert(threw);
    expect_text(text, before);
}

void test_single_erase_positions() {
    runic::EngineText text("single-erase-test");
    text.insert(0, "planet");

    text.erase(0);
    expect_text(text, "lanet");

    text.erase(2);
    expect_text(text, "laet");

    text.erase(text.text().size() - 1);
    expect_text(text, "lae");
}

void test_single_erase_skips_tombstones() {
    runic::EngineText text("tombstone-test");
    text.insert(0, "abcde");

    text.erase(1);
    expect_text(text, "acde");

    text.erase(1);
    expect_text(text, "ade");
}

void test_single_erase_out_of_range() {
    runic::EngineText text("single-range-test");
    text.insert(0, "abc");

    expect_single_erase_out_of_range(text, 3);
    expect_single_erase_out_of_range(
        text,
        std::numeric_limits<size_t>::max()
    );

    runic::EngineText empty_text("empty-single-range-test");
    expect_single_erase_out_of_range(empty_text, 0);
}

void test_range_erase_from_middle() {
    runic::EngineText text("middle-range-test");
    text.insert(0, "planet");

    text.erase(2, 2);
    expect_text(text, "plet");
}

void test_range_erase_at_beginning_and_end() {
    runic::EngineText text("edge-range-test");
    text.insert(0, "abcdef");

    text.erase(0, 2);
    expect_text(text, "cdef");

    text.erase(2, 2);
    expect_text(text, "cd");

    text.erase(0, 2);
    expect_text(text, "");
}

void test_range_erase_entire_text() {
    runic::EngineText text("full-range-test");
    text.insert(0, "erase everything");

    text.erase(0, text.text().size());
    expect_text(text, "");
}

void test_zero_count_range_is_a_no_op() {
    runic::EngineText text("zero-count-test");
    text.insert(0, "abc");

    text.erase(1, 0);
    expect_text(text, "abc");

    text.erase(text.text().size(), 0);
    expect_text(text, "abc");

    runic::EngineText empty_text("empty-zero-count-test");
    empty_text.erase(0, 0);
    expect_text(empty_text, "");
}

void test_out_of_range_ranges_do_not_modify_text() {
    runic::EngineText text("invalid-range-test");
    text.insert(0, "abc");

    expect_range_erase_out_of_range(text, 4, 0);
    expect_range_erase_out_of_range(text, 3, 1);
    expect_range_erase_out_of_range(text, 2, 2);
    expect_range_erase_out_of_range(
        text,
        std::numeric_limits<size_t>::max(),
        1
    );
}

} 

int main() {
    test_single_erase_positions();
    test_single_erase_skips_tombstones();
    test_single_erase_out_of_range();
    test_range_erase_from_middle();
    test_range_erase_at_beginning_and_end();
    test_range_erase_entire_text();
    test_zero_count_range_is_a_no_op();
    test_out_of_range_ranges_do_not_modify_text();
}
