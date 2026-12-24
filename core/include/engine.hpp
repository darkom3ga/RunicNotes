#pragma once

#include <string>
#include <vector>
#include <optional>
#include <cstddef>

namespace runic {

struct ID {
    int counter;
    std::string replica;
 
    // This is custom type so the c++ doesnt know how to comapre two id 
    // so operator== is a fucntion which defines how the == means for id ( operator overloading )
    // other is RHS( id2 of id1==id2) , & pass by reference and const means other(id2) will not change inside this fucntion 
    bool operator==(const ID& other) const {  
        return counter == other.counter &&
               replica == other.replica;
    }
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
    std::size_t  visible_count_ = 0 ;
    int counter_;
    
    std::optional<size_t> left_neighbor_for_insert(size_t visible_index) const;

    // Visible index -> internal node index (for deletion)
    std::optional<size_t> nth_visible_node_index(
        size_t visible_index
    ) const;

public:
    explicit EngineText(std::string replica = "local");

    void insert(size_t visible_index, char value);
    void insert(size_t visible_index, const std::string& text);
    void erase(size_t visible_index);
    void erase(size_t visible_index, size_t count);
    std::string text() const;
};

}


