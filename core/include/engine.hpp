#pragma once

#include <string>
#include <vector>
#include <optional>
#include <cstddef>
#include <compare>

namespace runic {

struct ID {
    int counter;
    std::string replica;
 
    // This is custom type so the c++ doesnt know how to comapre two id 
    // so operator== is a fucntion which defines how the == means for id ( operator overloading )
    // other is RHS( id2 of id1==id2) , & pass by reference and const means other(id2) will not change inside this fucntion 
    std::strong_ordering operator<=>(const ID& other) const {
        if (auto result = counter <=> other.counter; result != 0) {
            return result;
        }
        return replica <=> other.replica;
    }
    bool operator==(const ID& other) const = default;
};

struct Node {
    ID id;
    ID after_id;
    char value;
    bool deleted;
};

class EngineText {
private:
    std::vector<Node> nodes_;
    std::string replica_;
    std::vector<Node> pending_inserts_;
    std::vector<ID> pending_deletes_;
    std::size_t  visible_count_ = 0 ;
    int counter_;
    
    std::optional<size_t> left_neighbor_for_insert(size_t visible_index) const;

    std::optional<size_t> nth_visible_node_index(
        size_t visible_index
    ) const;
    std::optional<size_t> find_node_index(const ID& id) const;
    bool try_insert_now(const Node& node);
    void flush_pending();

public:
    explicit EngineText(std::string replica = "local");

    Node insert(size_t visible_index, char value);
    std::vector<Node> insert(size_t visible_index, const std::string& text);
    ID erase(size_t visible_index);
    std::vector<ID> erase(size_t visible_index, size_t count);
    void apply_insert(const Node& node);
    void apply_delete(const ID& target_id);
    std::string text() const;
    size_t size() const noexcept;
    bool empty() const noexcept;
    const std::string& replica() const noexcept;
    size_t pending_count() const noexcept;
};

}


