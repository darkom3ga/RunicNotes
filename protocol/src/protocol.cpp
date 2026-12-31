#include "protocol.hpp"

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <type_traits>

namespace runic::protocol {
namespace {

using json = nlohmann::json;

json serialize_id(const runic::ID& id) {
    return json{
        {"counter", id.counter},
        {"replica", id.replica}
    };
}

runic::ID deserialize_id(const json& value) {
    return runic::ID{
        value.at("counter").get<int>(),
        value.at("replica").get<std::string>()
    };
}

std::string_view kind_to_string(MessageKind kind) {
    switch (kind) {
    case MessageKind::OpBatch:
        return "op_batch";
    case MessageKind::SyncRequest:
        return "sync_request";
    case MessageKind::SyncResponse:
        return "sync_response";
    }

    throw std::invalid_argument("Unknown message kind");
}

MessageKind kind_from_string(const std::string& kind) {
    if (kind == "op_batch") {
        return MessageKind::OpBatch;
    }
    if (kind == "sync_request") {
        return MessageKind::SyncRequest;
    }
    if (kind == "sync_response") {
        return MessageKind::SyncResponse;
    }

    throw std::invalid_argument("Unknown message kind: " + kind);
}

} // namespace

std::string serialize_ops(const std::vector<runic::Operation>& ops) {
    json encoded = json::array();

    for (const auto& op : ops) {
        encoded.push_back(std::visit(
            [](const auto& value) -> json {
                using Op = std::decay_t<decltype(value)>;

                if constexpr (std::is_same_v<Op, runic::InsertOp>) {
                    return json{
                        {"type", "insert"},
                        {"id", serialize_id(value.id)},
                        {"after_id", serialize_id(value.after_id)},
                        {"value", static_cast<unsigned char>(value.value)}
                    };
                } else {
                    return json{
                        {"type", "delete"},
                        {"target_id", serialize_id(value.target_id)}
                    };
                }
            },
            op
        ));
    }

    return encoded.dump();
}

std::vector<runic::Operation> deserialize_ops(std::string_view data) {
    const json encoded = json::parse(data.begin(), data.end());

    if (!encoded.is_array()) {
        throw std::invalid_argument("Operation batch must be a JSON array");
    }

    std::vector<runic::Operation> ops;
    ops.reserve(encoded.size());

    for (const json& item : encoded) {
        const std::string type = item.at("type").get<std::string>();

        if (type == "insert") {
            const int byte = item.at("value").get<int>();
            if (byte < 0 || byte > 255) {
                throw std::invalid_argument("Insert value must be a byte");
            }

            ops.emplace_back(runic::InsertOp{
                deserialize_id(item.at("id")),
                deserialize_id(item.at("after_id")),
                static_cast<char>(static_cast<unsigned char>(byte))
            });
        } else if (type == "delete") {
            ops.emplace_back(runic::DeleteOp{
                deserialize_id(item.at("target_id"))
            });
        } else {
            throw std::invalid_argument("Unknown operation type: " + type);
        }
    }

    return ops;
}

std::string serialize_envelope(const Envelope& envelope) {
    return json{
        {"version", envelope.version},
        {"doc_id", envelope.doc_id},
        {"sender", envelope.sender},
        {"kind", kind_to_string(envelope.kind)},
        {"payload", envelope.payload}
    }.dump();
}

Envelope deserialize_envelope(std::string_view data) {
    const json encoded = json::parse(data.begin(), data.end());

    return Envelope{
        encoded.at("version").get<int>(),
        encoded.at("doc_id").get<std::string>(),
        encoded.at("sender").get<std::string>(),
        kind_from_string(encoded.at("kind").get<std::string>()),
        encoded.at("payload").get<std::string>()
    };
}

} // namespace runic::protocol