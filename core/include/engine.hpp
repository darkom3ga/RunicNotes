#pragma once

#include <string>
#include <vector>
#include <optional>
#include <cstddef>
#include "ops.hpp"
namespace runic {



class EngineText {
private:

    struct StorageNode  {
        ID id;
        ID after_id;
        char value;
        bool deleted;
    };
    std::vector<StorageNode> nodes_;
    std::string replica_;
    std::vector<InsertOp> pending_inserts_;
    std::vector<ID> pending_deletes_;
    std::size_t  visible_count_ = 0 ;
    int counter_;
    
    std::optional<size_t> left_neighbor_for_insert(size_t visible_index) const;

    std::optional<size_t> nth_visible_node_index(
        size_t visible_index
    ) const;
    std::optional<size_t> find_node_index(const ID& id) const;
    bool try_insert_now(const InsertOp& op);
    void apply_insert(const InsertOp& op);
    void apply_delete(const ID& target_id);
    void flush_pending();

public:
    explicit EngineText(std::string replica = "local");

    InsertOp insert(size_t visible_index, char value);
    std::vector<InsertOp> insert(size_t visible_index, const std::string& text);
    DeleteOp erase(size_t visible_index);
    std::vector<DeleteOp> erase(size_t visible_index, size_t count);
    void apply(const Operation& op);
    std::string text() const;
    size_t size() const noexcept;
    bool empty() const noexcept;
    const std::string& replica() const noexcept;
    size_t pending_count() const noexcept;
};

}


