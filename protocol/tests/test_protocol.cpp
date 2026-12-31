#include "engine.hpp"
#include "protocol.hpp"

#include <cassert>
#include <string>
#include <vector>

namespace {

void test_operation_round_trip() {
    using runic::ID;
    using runic::Operation;

    const std::vector<Operation> ops{
        runic::InsertOp{ID{1, "A"}, ID{0, ""}, '\n'},
        runic::InsertOp{ID{2, "A"}, ID{1, "A"}, '"'},
        runic::InsertOp{ID{3, "A"}, ID{2, "A"}, '\0'},
        runic::DeleteOp{ID{3, "A"}}
    };

    const auto decoded = runic::protocol::deserialize_ops(
        runic::protocol::serialize_ops(ops)
    );

    assert(decoded.size() == ops.size());

    for (std::size_t i = 0; i < 3; ++i) {
        const auto& expected = std::get<runic::InsertOp>(ops[i]);
        const auto& actual = std::get<runic::InsertOp>(decoded[i]);

        assert(actual.id == expected.id);
        assert(actual.after_id == expected.after_id);
        assert(actual.value == expected.value);
    }

    const auto& expected_delete = std::get<runic::DeleteOp>(ops[3]);
    const auto& actual_delete = std::get<runic::DeleteOp>(decoded[3]);
    assert(actual_delete.target_id == expected_delete.target_id);
}

void test_envelope_round_trip() {
    const runic::protocol::Envelope envelope{
        1,
        "document-1",
        "replica-A",
        runic::protocol::MessageKind::OpBatch,
        R"([{"type":"example"}])"
    };

    const auto decoded = runic::protocol::deserialize_envelope(
        runic::protocol::serialize_envelope(envelope)
    );

    assert(decoded.version == envelope.version);
    assert(decoded.doc_id == envelope.doc_id);
    assert(decoded.sender == envelope.sender);
    assert(decoded.kind == envelope.kind);
    assert(decoded.payload == envelope.payload);
}

void test_serialized_batch_applies_to_another_replica() {
    runic::EngineText replica_a("A");
    runic::EngineText replica_b("B");

    std::vector<runic::Operation> batch;

    for (const auto& op : replica_a.insert(0, "abc")) {
        batch.emplace_back(op);
    }
    batch.emplace_back(replica_a.erase(1));

    const std::string wire_data = runic::protocol::serialize_ops(batch);
    const auto received = runic::protocol::deserialize_ops(wire_data);

    for (const auto& op : received) {
        replica_b.apply(op);
    }

    assert(replica_a.text() == "ac");
    assert(replica_a.text() == replica_b.text());
}

} 

int main() {
    test_operation_round_trip();
    test_envelope_round_trip();
    test_serialized_batch_applies_to_another_replica();
}