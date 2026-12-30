#include "engine.hpp"
#include <algorithm>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>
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

InsertOp  EngineText::insert(size_t visible_index, char value) {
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

    InsertOp op{
        ID{counter_++, replica_},
        after_id,
        value
    };
    nodes_.insert(nodes_.begin() + insertion_position, StorageNode{op.id, op.after_id, op.value, false});
    ++visible_count_;
    return op;
}

std::vector<InsertOp> EngineText::insert(size_t visible_index, const std::string& text) {
    std::vector<InsertOp> ops;
    if (visible_index > visible_count_) {
        throw std::out_of_range("EngineText::insert: index out of range");
    }

    size_t current_index = visible_index;
    for (char value : text) {
        ops.push_back(insert(current_index, value));
        ++current_index;
    }
    return ops;
}
DeleteOp EngineText::erase(size_t visible_index) {
    if (visible_index >= visible_count_) {
        throw std::out_of_range("EngineText::erase: index out of range");
    }
    std::optional<size_t> node_index = nth_visible_node_index(visible_index);
    nodes_[*node_index].deleted = true;
    --visible_count_;
    return DeleteOp{ nodes_[*node_index].id };
}

std::vector<DeleteOp> EngineText::erase(size_t visible_index, size_t count){
    

    // visible index is the start index of the delttion ( not the backward which is general intution )
    // This part check if the cursor is out of bond || or if there there is overflow 
    if (visible_index > visible_count_ || count > visible_count_ - visible_index ) {
        throw std::out_of_range("EngineText::erase: index out of range");
        //visible_index > visible_count_ in this ">" is deliberately chosen isntead of ">=" to prevent the writing of special case for 0 count in future 
        // this can be taken as a no-op as it wont proceed due to the next count==0 condition  
    }
    if ( count ==0){
        return {};
    }
    std::vector<DeleteOp> deleted_ops;
    size_t current_visible_index = 0;
    size_t erased_count = 0;   

    // TODO: this is worst case O(nodes.szie())/ O(n) complexity maybe need to implement a structure that tracks visible-node counts in subtrees, such as an order-statistics tree or implicit treap for RSA method its difficult . maybe ? need to switch ?
    for (StorageNode& node : nodes_) {
        if (node.deleted) {
            continue;
        }

        if (current_visible_index >= visible_index) {
            node.deleted = true;
            deleted_ops.push_back(DeleteOp{ node.id });
            ++erased_count;
        }

        ++current_visible_index;

        if (erased_count == count) {
            break;
        }
    }
    visible_count_ -= count;
    return deleted_ops;
}

std::optional<size_t> EngineText::find_node_index(const ID& id) const {
    for (size_t i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].id == id) {
            return i;
        }
    }
    return std::nullopt;
}

bool EngineText::try_insert_now(const InsertOp& op) {
    // check if the character exists 
    if (find_node_index(op.id).has_value()) {
        return true;}

    size_t pos = 0;
    if (op.after_id != ID{0, ""}) {
        // finding the value (id) after which the new char has to be inserted 
        std::optional<size_t> parent_index = find_node_index(op.after_id);
        if (!parent_index.has_value()) {
            return false;
        }
        pos = *parent_index + 1;
    }

    while (pos < nodes_.size() && nodes_[pos].id > op.id) {
        ++pos;
    }

    nodes_.insert(
        nodes_.begin() + pos,
        StorageNode{op.id, op.after_id, op.value, false}
    );
    ++visible_count_;
    counter_ = std::max(counter_, op.id.counter + 1);
    return true;
}

void EngineText::flush_pending() {
    bool progressed = true;
    while (progressed) {
        progressed = false;

        std::vector<InsertOp> remaining_inserts;
        remaining_inserts.reserve(pending_inserts_.size());
        for (const InsertOp& pending : pending_inserts_) {
            if (try_insert_now(pending)) {
                progressed = true;
            } else {
                remaining_inserts.push_back(pending);
            }
        }
        pending_inserts_ = std::move(remaining_inserts);

        std::vector<ID> remaining_deletes;
        remaining_deletes.reserve(pending_deletes_.size());
        for (const ID& target_id : pending_deletes_) {
            std::optional<size_t> idx = find_node_index(target_id);
            if (idx.has_value()) {
                if (!nodes_[*idx].deleted) {
                    nodes_[*idx].deleted = true;
                    --visible_count_;
                }
                progressed = true;
            } else {
                remaining_deletes.push_back(target_id);
            }
        }
        pending_deletes_ = std::move(remaining_deletes);
    }
}

void EngineText::apply_insert(const InsertOp& op) {
    if (try_insert_now(op)) {
        flush_pending();
    } else {
        pending_inserts_.push_back(op);
    }
}

void EngineText::apply_delete(const ID& target_id) {
    std::optional<size_t> idx = find_node_index(target_id);
    if (idx.has_value()) {
        if (!nodes_[*idx].deleted) {
            nodes_[*idx].deleted = true;
            --visible_count_;
        }
    } else {
        pending_deletes_.push_back(target_id);
    }
}

void EngineText::apply(const Operation& op) {
    std::visit([this](const auto& concrete_op) {
        using T = std::decay_t<decltype(concrete_op)>;
        if constexpr (std::is_same_v<T, InsertOp>) {
            apply_insert(concrete_op);
        } else if constexpr (std::is_same_v<T, DeleteOp>) {
            apply_delete(concrete_op.target_id);
        }
    }, op);
}


std::string EngineText::text() const {
    std::string result;
    for (const StorageNode& node : nodes_) {
        if (!node.deleted) {
            result.push_back(node.value);
        }
    }
    return result;
}
size_t EngineText::size() const noexcept {
    return visible_count_;
}

bool EngineText::empty() const noexcept {
    return visible_count_ == 0;
}

const std::string& EngineText::replica() const noexcept {
    return replica_;
}

size_t EngineText::pending_count() const noexcept {
    return pending_inserts_.size() + pending_deletes_.size();
}

}