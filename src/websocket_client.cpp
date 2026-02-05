#include "websocket_client.h"
#include <iostream> 

namespace TradeSim {

WebSocketClient::WebSocketClient() : _isConnected(false) {

    _webSocket.setOnMessageCallback(
        [this](const ix::WebSocketMessagePtr& msg) {
            this->onSocketMessage(msg);
        }
    );
    std::cout << "WebSocketClient: Initialized." << std::endl;
}

WebSocketClient::~WebSocketClient() {
    std::cout << "WebSocketClient: Destructor called." << std::endl;
    if (_isConnected.load()) {
        disconnect();
    }
}

void WebSocketClient::setUri(const std::string& uri) {
    _uri = uri;
    _webSocket.setUrl(_uri);
    std::cout << "WebSocketClient: URI set to " << _uri << std::endl;
}

void WebSocketClient::connect() {
    if (_isConnected.load()) {
        std::cout << "WebSocketClient: Already connected or connecting." << std::endl;
        return;
    }
    if (_uri.empty()) {
        std::cerr << "WebSocketClient: Error - URI not set before connecting." << std::endl;
        if (_onErrorCallback) {
            ix::WebSocketErrorInfo errorInfo;
            errorInfo.retries = 0;
            errorInfo.wait_time = 0;
            errorInfo.http_status = 0; 
            errorInfo.reason = "URI not set before attempting to connect.";
            errorInfo.decompressionError = false;
            _onErrorCallback(errorInfo);
        }
        return;
    }

    std::cout << "WebSocketClient: Attempting to connect to " << _uri << "..." << std::endl;

    _webSocket.start();
}

void WebSocketClient::disconnect() {
    if (!_isConnected.load() && _webSocket.getReadyState() == ix::ReadyState::Closed) {
        std::cout << "WebSocketClient: Already disconnected." << std::endl;
        return;
    }
    std::cout << "WebSocketClient: Disconnecting..." << std::endl;
    _webSocket.stop(); 
}

bool WebSocketClient::isConnected() const {
    return _isConnected.load();
}

void WebSocketClient::sendMessage(const std::string& message) {
    if (!_isConnected.load()) {
        std::cerr << "WebSocketClient: Cannot send message, not connected." << std::endl;
        return;
    }
    _webSocket.send(message);
}

void WebSocketClient::sendMessage(const nlohmann::json& json_message) {
    sendMessage(json_message.dump()); 
}

void WebSocketClient::setOnMessageCallback(OnMessageCallback callback) {
    _onMessageCallback = std::move(callback);
}

void WebSocketClient::setOnOpenCallback(OnOpenCallback callback) {
    _onOpenCallback = std::move(callback);
}

void WebSocketClient::setOnCloseCallback(OnCloseCallback callback) {
    _onCloseCallback = std::move(callback);
}

void WebSocketClient::setOnErrorCallback(OnErrorCallback callback) {
    _onErrorCallback = std::move(callback);
}

void WebSocketClient::onSocketMessage(const ix::WebSocketMessagePtr& msg) {
    switch (msg->type) {
        case ix::WebSocketMessageType::Open:
            _isConnected.store(true);
            std::cout << "WebSocketClient: Connection established. SID: " << msg->openInfo.uri<< std::endl;  //.sid
            if (_onOpenCallback) {
                _onOpenCallback();
            }
            break;

        case ix::WebSocketMessageType::Message:
            if (_onMessageCallback) {
                try {
                    nlohmann::json jsonData = nlohmann::json::parse(msg->str);
                    _onMessageCallback(jsonData);
                } catch (const nlohmann::json::parse_error& e) {
                    std::cerr << "WebSocketClient: JSON parse error: " << e.what() << std::endl;
                    std::cerr << "WebSocketClient: Faulty JSON string: " << msg->str << std::endl;
                }
            }
            break;

        case ix::WebSocketMessageType::Close:
            _isConnected.store(false);
            std::cout << "WebSocketClient: Connection closed. Code: " << msg->closeInfo.code
                      << ", Reason: " << msg->closeInfo.reason
                      << ", Remote: " << std::boolalpha << msg->closeInfo.remote << std::endl;
            if (_onCloseCallback) {
                _onCloseCallback(msg->closeInfo);
            }
            break;

        case ix::WebSocketMessageType::Error:
            _isConnected.store(false); 
            std::cerr << "WebSocketClient: Error occurred. "
                      << "Reason: " << msg->errorInfo.reason
                      << ", Retries: " << msg->errorInfo.retries
                      << ", HTTP Status: " << msg->errorInfo.http_status << std::endl;
            if (_onErrorCallback) {
                _onErrorCallback(msg->errorInfo);
            }
            break;

        case ix::WebSocketMessageType::Ping:
            break;

        case ix::WebSocketMessageType::Pong:
            break;

        case ix::WebSocketMessageType::Fragment:
            break;
    }
}

} 