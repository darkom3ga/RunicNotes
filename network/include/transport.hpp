#pragma once
#include <functional>
#include <string>
#include <string_view>

namespace runic::network {

class ITransport {
public:
    using MessageHandler = std::function<void(std::string_view raw_message)>;

    virtual ~ITransport() = default;
    virtual void send(const std::string& raw_message) = 0;
    virtual void on_receive(MessageHandler handler) = 0;
};

}