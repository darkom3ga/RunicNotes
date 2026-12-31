#pragma once

#include "ops.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace runic::protocol {

    std::string serialize_ops(const std::vector<runic::Operation>& ops);
    std::vector<runic::Operation> deserialize_ops(std::string_view data);

    enum class MessageKind {
        OpBatch,
        SyncRequest,
        SyncResponse
    };

    struct Envelope {
        int version = 1;
        std::string doc_id;
        std::string sender;
        MessageKind kind = MessageKind::OpBatch;
        std::string payload;
    };

    std::string serialize_envelope(const Envelope& envelope);
    Envelope deserialize_envelope(std::string_view data);

} 