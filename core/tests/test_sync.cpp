#include "engine.hpp"

#include <cassert>
#include <string>
#include <vector>

namespace {

void expect_text(const runic::EngineText& text, const std::string& expected) {
    assert(text.text() == expected);
}

void test_insert_operations_replicate_and_are_idempotent() {
    runic::EngineText source("source");
    runic::EngineText replica("replica");

    const std::vector<runic::Node> operations = source.insert(0, "sync");
    for (const runic::Node& operation : operations) {
        replica.apply_insert(operation);
    }
    expect_text(replica, "sync");

    for (const runic::Node& operation : operations) {
        replica.apply_insert(operation);
    }
    expect_text(replica, "sync");
}

void test_dependent_inserts_can_arrive_out_of_order() {
    runic::EngineText source("source");
    const std::vector<runic::Node> operations = source.insert(0, "chain");
    runic::EngineText replica("replica");

    for (auto operation = operations.rbegin(); operation != operations.rend(); ++operation) {
        replica.apply_insert(*operation);
    }

    expect_text(replica, "chain");
}

void test_concurrent_inserts_converge_independent_of_delivery_order() {
    runic::EngineText seed("seed");
    const runic::Node base = seed.insert(0, 'r');

    runic::EngineText replica_a("A");
    runic::EngineText replica_b("B");
    replica_a.apply_insert(base);
    replica_b.apply_insert(base);

    const runic::Node insert_a = replica_a.insert(1, 'x');
    const runic::Node insert_b = replica_b.insert(1, 'y');

    runic::EngineText receive_a("receive-a");
    receive_a.apply_insert(base);
    receive_a.apply_insert(insert_a);
    receive_a.apply_insert(insert_b);

    runic::EngineText receive_b("receive-b");
    receive_b.apply_insert(base);
    receive_b.apply_insert(insert_b);
    receive_b.apply_insert(insert_a);

    expect_text(receive_a, "ryx");
    expect_text(receive_b, "ryx");

    replica_a.apply_insert(insert_b);
    replica_b.apply_insert(insert_a);
    expect_text(replica_a, "ryx");
    expect_text(replica_b, "ryx");
}

void test_delete_operations_replicate() {
    runic::EngineText source("source");
    runic::EngineText replica("replica");
    const std::vector<runic::Node> inserts = source.insert(0, "abc");
    for (const runic::Node& operation : inserts) {
        replica.apply_insert(operation);
    }
    expect_text(replica, "abc");

    const std::vector<runic::ID> deleted_ids = source.erase(1, 1);
    assert(deleted_ids.size() == 1);
    assert(deleted_ids[0] == inserts[1].id);
    for (const runic::ID& id : deleted_ids) {
        replica.apply_delete(id);
    }
    expect_text(source, "ac");
    expect_text(replica, "ac");
}

void test_delete_before_insert_is_applied_when_insert_arrives() {
    runic::EngineText source("source");
    const runic::Node operation = source.insert(0, 'x');
    runic::EngineText replica("replica");

    replica.apply_delete(operation.id);
    replica.apply_insert(operation);
    expect_text(replica, "");

    replica.apply_delete(operation.id);
    expect_text(replica, "");
}

void test_duplicate_pending_deletes_only_decrement_visibility_once() {
    runic::EngineText source("source");
    const runic::Node operation = source.insert(0, 'x');
    runic::EngineText replica("replica");

    replica.apply_delete(operation.id);
    replica.apply_delete(operation.id);
    replica.apply_insert(operation);
    expect_text(replica, "");

    replica.insert(0, 'y');
    expect_text(replica, "y");
}

void test_child_of_deleted_insert_remains_visible() {
    runic::EngineText source("source");
    const runic::Node parent = source.insert(0, 'p');
    const runic::Node child = source.insert(1, 'c');
    runic::EngineText replica("replica");

    replica.apply_delete(parent.id);
    replica.apply_insert(child);
    replica.apply_insert(parent);

    expect_text(replica, "c");
}

void test_unknown_parent_insert_is_applied_when_parent_arrives() {
    runic::EngineText source("source");
    const std::vector<runic::Node> operations = source.insert(0, "abc");
    runic::EngineText replica("replica");

    replica.apply_insert(operations[2]);
    replica.apply_insert(operations[1]);
    expect_text(replica, "");

    replica.apply_insert(operations[0]);
    expect_text(replica, "abc");
}

void test_concurrent_erase_and_insert_after_erased_node_converge() {
    runic::EngineText seed("seed");
    const std::vector<runic::Node> initial = seed.insert(0, "ab");

    runic::EngineText replica_a("A");
    runic::EngineText replica_b("B");
    for (const runic::Node& op : initial) {
        replica_a.apply_insert(op);
        replica_b.apply_insert(op);
    }

    const runic::ID erased_a = replica_a.erase(0);
    const runic::Node inserted_x = replica_b.insert(1, 'X');

    replica_a.apply_insert(inserted_x);
    replica_b.apply_delete(erased_a);

    expect_text(replica_a, "Xb");
    expect_text(replica_b, "Xb");
}

}  // namespace

int main() {
    test_insert_operations_replicate_and_are_idempotent();
    test_dependent_inserts_can_arrive_out_of_order();
    test_concurrent_inserts_converge_independent_of_delivery_order();
    test_delete_operations_replicate();
    test_delete_before_insert_is_applied_when_insert_arrives();
    test_duplicate_pending_deletes_only_decrement_visibility_once();
    test_child_of_deleted_insert_remains_visible();
    test_unknown_parent_insert_is_applied_when_parent_arrives();
    test_concurrent_erase_and_insert_after_erased_node_converge();
}
