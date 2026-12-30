#pragma once

#include <compare>
#include <string>
#include <variant>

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

    struct InsertOp {
        ID id;
        ID after_id;
        char value;
    };

    struct DeleteOp {
        ID target_id;
    };

    using Operation = std::variant<InsertOp, DeleteOp>;

} 
