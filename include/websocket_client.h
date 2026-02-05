
#pragma once

#include <ixwebsocket/IXWebSocket.h>
#include <nlohmann/json.hpp>
#include <string>
#include <functional>
#include <atomic>
#include <memory> 

namespace TradeSim {

class WebSocketClient {
public:
    using OnMessageCallback = std::function<void(const nlohmann::json& )>;
    using OnOpenCallback = std::function<void()>;
    using OnCloseCallback = std::function<void(const ix::WebSocketCloseInfo& )>;
    using OnErrorCallback = std::function<void(const ix::WebSocketErrorInfo& )>;

    WebSocketClient();
    ~WebSocketClient();

    void setUri(const std::string& uri);
    void connect();
    void disconnect();
    bool isConnected() const;

    void sendMessage(const std::string& message);
    void sendMessage(const nlohmann::json& message);

    void setOnMessageCallback(OnMessageCallback callback);
    void setOnOpenCallback(OnOpenCallback callback);
    void setOnCloseCallback(OnCloseCallback callback);
    void setOnErrorCallback(OnErrorCallback callback);

private:
    std::string _uri;
    ix::WebSocket _webSocket;
    std::atomic<bool> _isConnected;

    OnMessageCallback _onMessageCallback;
    OnOpenCallback _onOpenCallback;
    OnCloseCallback _onCloseCallback;
    OnErrorCallback _onErrorCallback;

    void onSocketMessage(const ix::WebSocketMessagePtr& msg);
};

} 