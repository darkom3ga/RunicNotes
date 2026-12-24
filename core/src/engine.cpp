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
    // can use the "this->text.size()" instead of the "visible_count_" but hsi was better due to removal of constant calc of size
    // due to visible_count_ is there ++visible_count_ or --visible_count_ must be implemented in insert/erase 
    if (visible_index > visible_count_) {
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
    ++visible_count_;
}

void EngineText::insert(size_t visible_index, const std::string& text) {
    if (visible_index > visible_count_) {
        throw std::out_of_range("EngineText::insert: index out of range");
    }

    size_t current_index = visible_index;
    for (char value : text) {
        insert(current_index, value);
        ++current_index;
    }
}
void EngineText::erase(size_t visible_index) {
    if (visible_index >= visible_count_) {
        throw std::out_of_range("EngineText::erase: index out of range");
    }
    std::optional<size_t> node_index = nth_visible_node_index(visible_index);
    nodes_[*node_index].deleted = true;
    --visible_count_;
}

void EngineText::erase(size_t visible_index, size_t count){
    // visible index is the start index of the delttion ( not the backward which is general intution )
    // This part check if the cursor is out of bond || or if there there is overflow 
    if (visible_index > visible_count_ || count > visible_count_ - visible_index ) {
        throw std::out_of_range("EngineText::erase: index out of range");
        //visible_index > visible_count_ in this ">" is deliberately chosen isntead of ">=" to prevent the writing of special case for 0 count in future 
        // this can be taken as a no-op as it wont proceed due to the next count==0 condition  
    }
    if ( count ==0){
        return;
    }
    size_t current_visible_index = 0;
    size_t erased_count = 0;   

    // TODO: this is worst case O(nodes.szie())/ O(n) complexity maybe need to implement a structure that tracks visible-node counts in subtrees, such as an order-statistics tree or implicit treap for RSA method its difficult . maybe ? need to switch ?
    for (Node& node : nodes_) {
        if (node.deleted) {
            continue;
        }

        if (current_visible_index >= visible_index) {
            node.deleted = true;
            ++erased_count;
        }

        ++current_visible_index;

        if (erased_count == count) {
            break;
        }
    }
    visible_count_ -= count;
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