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

    const std::vector<runic::InsertOp> operations = source.insert(0, "sync");
    for (const runic::InsertOp& operation : operations) {
        replica.apply(operation);
    }
    expect_text(replica, "sync");

    for (const runic::InsertOp& operation : operations) {
        replica.apply(operation);
    }
    expect_text(replica, "sync");
}

void test_dependent_inserts_can_arrive_out_of_order() {
    runic::EngineText source("source");
    const std::vector<runic::InsertOp> operations = source.insert(0, "chain");
    runic::EngineText replica("replica");

    for (auto operation = operations.rbegin(); operation != operations.rend(); ++operation) {
        replica.apply(*operation);
    }

    expect_text(replica, "chain");
}

void test_concurrent_inserts_converge_independent_of_delivery_order() {
    runic::EngineText seed("seed");
    const runic::InsertOp base = seed.insert(0, 'r');

    runic::EngineText replica_a("A");
    runic::EngineText replica_b("B");
    replica_a.apply(base);
    replica_b.apply(base);

    const runic::InsertOp insert_a = replica_a.insert(1, 'x');
    const runic::InsertOp insert_b = replica_b.insert(1, 'y');

    runic::EngineText receive_a("receive-a");
    receive_a.apply(base);
    receive_a.apply(insert_a);
    receive_a.apply(insert_b);

    runic::EngineText receive_b("receive-b");
    receive_b.apply(base);
    receive_b.apply(insert_b);
    receive_b.apply(insert_a);

    expect_text(receive_a, "ryx");
    expect_text(receive_b, "ryx");

    replica_a.apply(insert_b);
    replica_b.apply(insert_a);
    expect_text(replica_a, "ryx");
    expect_text(replica_b, "ryx");
}

void test_delete_operations_replicate() {
    runic::EngineText source("source");
    runic::EngineText replica("replica");
    const std::vector<runic::InsertOp> inserts = source.insert(0, "abc");
    for (const runic::InsertOp& operation : inserts) {
        replica.apply(operation);
    }
    expect_text(replica, "abc");

    const std::vector<runic::DeleteOp> deleted_ops = source.erase(1, 1);
    assert(deleted_ops.size() == 1);
    assert(deleted_ops[0].target_id == inserts[1].id);
    for (const runic::DeleteOp& op : deleted_ops) {
        replica.apply(op);
    }
    expect_text(source, "ac");
    expect_text(replica, "ac");
}

void test_delete_before_insert_is_applied_when_insert_arrives() {
    runic::EngineText source("source");
    const runic::InsertOp operation = source.insert(0, 'x');
    runic::EngineText replica("replica");

    replica.apply(runic::DeleteOp{operation.id});
    replica.apply(operation);
    expect_text(replica, "");

    replica.apply(runic::DeleteOp{operation.id});
    expect_text(replica, "");
}

void test_duplicate_pending_deletes_only_decrement_visibility_once() {
    runic::EngineText source("source");
    const runic::InsertOp operation = source.insert(0, 'x');
    runic::EngineText replica("replica");

    replica.apply(runic::DeleteOp{operation.id});
    replica.apply(runic::DeleteOp{operation.id});
    replica.apply(operation);
    expect_text(replica, "");

    replica.insert(0, 'y');
    expect_text(replica, "y");
}

void test_child_of_deleted_insert_remains_visible() {
    runic::EngineText source("source");
    const runic::InsertOp parent = source.insert(0, 'p');
    const runic::InsertOp child = source.insert(1, 'c');
    runic::EngineText replica("replica");

    replica.apply(runic::DeleteOp{parent.id});
    replica.apply(child);
    replica.apply(parent);

    expect_text(replica, "c");
}

void test_unknown_parent_insert_is_applied_when_parent_arrives() {
    runic::EngineText source("source");
    const std::vector<runic::InsertOp> operations = source.insert(0, "abc");
    runic::EngineText replica("replica");

    replica.apply(operations[2]);
    replica.apply(operations[1]);
    expect_text(replica, "");

    replica.apply(operations[0]);
    expect_text(replica, "abc");
}

void test_concurrent_erase_and_insert_after_erased_node_converge() {
    runic::EngineText seed("seed");
    const std::vector<runic::InsertOp> initial = seed.insert(0, "ab");

    runic::EngineText replica_a("A");
    runic::EngineText replica_b("B");
    for (const runic::InsertOp& op : initial) {
        replica_a.apply(op);
        replica_b.apply(op);
    }

    const runic::DeleteOp erased_a = replica_a.erase(0);
    const runic::InsertOp inserted_x = replica_b.insert(1, 'X');

    replica_a.apply(inserted_x);
    replica_b.apply(erased_a);

    expect_text(replica_a, "Xb");
    expect_text(replica_b, "Xb");
}

void test_mixed_operation_batch_replicates() {
    runic::EngineText source("source");
    runic::EngineText replica("replica");

    std::vector<runic::Operation> batch;
    for (const runic::InsertOp& op : source.insert(0, "hello")) {
        batch.push_back(op);
    }
    for (const runic::DeleteOp& op : source.erase(1, 3)) {
        batch.push_back(op);
    }
    batch.push_back(source.insert(1, 'i'));

    for (const runic::Operation& op : batch) {
        replica.apply(op);
    }

    expect_text(source, "hio");
    expect_text(replica, "hio");
}

} 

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
    test_mixed_operation_batch_replicates();
}
