#include "engine.hpp"
#include <stdexcept>
#include <utility>

namespace runic {

EngineText::EngineText(std::string replica)
    : replica_(std::move(replica)), counter_(1) {}

std::optional<size_t> EngineText::left_neighbor_for_insert(
    size_t visible_index
) const {
    if (visible_index == 0) {
        return std::nullopt;
    }

    return nth_visible_node_index(visible_index - 1);
}

std::optional<size_t> EngineText::nth_visible_node_index(size_t visible_index) const {
    size_t visible_count = 0;

    for (size_t i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].deleted) {
            continue;
        }

        if (visible_count == visible_index) {
            return i;
        }
        ++visible_count;
    }

    return std::nullopt;
}

void EngineText::insert(size_t visible_index, char value) {
    if (visible_index > text().size()) {
        throw std::out_of_range("EngineText::insert: index out of range");
    }

    ID after_id{0, ""};
    size_t insertion_position = 0;
    std::optional<size_t> left_neighbor = left_neighbor_for_insert(visible_index);

    if (left_neighbor.has_value()) {
        size_t neighbor_index = left_neighbor.value();
        after_id = nodes_[neighbor_index].id;
        insertion_position = neighbor_index + 1;
    }

    Node node{
        ID{counter_++, replica_},
        after_id,
        value,
        false
    };
    nodes_.insert(nodes_.begin() + insertion_position, node);
}

void EngineText::insert(size_t visible_index, const std::string& text) {
    if (visible_index > this->text().size()) {
        throw std::out_of_range("EngineText::insert: index out of range");
    }

    size_t current_index = visible_index;
    for (char value : text) {
        insert(current_index, value);
        ++current_index;
    }
}

std::string EngineText::text() const {
    std::string result;
    for (const Node& node : nodes_) {
        if (!node.deleted) {
            result.push_back(node.value);
        }
    }
    return result;
}

}