#include "SimpleESPWifi.h"

SimpleESPWifi::~SimpleESPWifi() {
    stopWebServer();
    end();
}

bool SimpleESPWifi::begin(
    const char* ssid,
    const char* password,
    uint16_t tcpPort
) {
    if (ssid == nullptr || ssid[0] == '\0') {
        return false;
    }

    end();
    if (!startAP(ssid, password)) {
        return false;
    }

    tcpServer = new WiFiServer(tcpPort);
    if (tcpServer == nullptr) {
        return false;
    }

    tcpServer->begin();
    return true;
}

void SimpleESPWifi::end() {
    if (tcpServer != nullptr) {
        tcpServer->stop();
        delete tcpServer;
        tcpServer = nullptr;
    }

    tcpClient.stop();
    clearBuffer();
    clearReadOverflow();

    if (accessPointStarted) {
        stopAP();
    }
}

int SimpleESPWifi::available() {
    loop();
    return static_cast<int>(tcpMessageCount);
}

String SimpleESPWifi::readText() {
    if (tcpMessageCount == 0) {
        return String();
    }

    String message = tcpMessages[tcpMessageHead];
    tcpMessages[tcpMessageHead] = "";
    tcpMessageHead = (tcpMessageHead + 1) % TCP_MESSAGE_QUEUE_SIZE;
    --tcpMessageCount;
    return message;
}

bool SimpleESPWifi::sendTcpText(const String& text) {
    if (!tcpClient.connected()) {
        return false;
    }

    return tcpClient.write(
        reinterpret_cast<const uint8_t*>(text.c_str()),
        text.length()
    ) == text.length();
}

void SimpleESPWifi::clearBuffer() {
    for (String& message : tcpMessages) {
        message = "";
    }

    tcpLineBuffer = "";
    tcpMessageHead = 0;
    tcpMessageCount = 0;
    tcpDiscardingLongLine = false;
}

bool SimpleESPWifi::hasReadOverflow() const {
    return tcpReadOverflow;
}

void SimpleESPWifi::clearReadOverflow() {
    tcpReadOverflow = false;
}

void SimpleESPWifi::processTcpInput() {
    while (tcpClient.connected() && tcpClient.available() > 0) {
        const int value = tcpClient.read();
        if (value < 0) {
            break;
        }

        const char character = static_cast<char>(value);
        if (character == '\n') {
            if (!tcpDiscardingLongLine) {
                if (tcpLineBuffer.length() > 0 &&
                    tcpLineBuffer[tcpLineBuffer.length() - 1] == '\r') {
                    tcpLineBuffer.remove(tcpLineBuffer.length() - 1);
                }

                if (tcpLineBuffer.length() > 0) {
                    if (tcpMessageCount == TCP_MESSAGE_QUEUE_SIZE) {
                        tcpReadOverflow = true;
                    } else {
                        const size_t tail =
                            (tcpMessageHead + tcpMessageCount) %
                            TCP_MESSAGE_QUEUE_SIZE;
                        tcpMessages[tail] = tcpLineBuffer;
                        ++tcpMessageCount;
                    }
                }
            }

            tcpLineBuffer = "";
            tcpDiscardingLongLine = false;
        } else if (!tcpDiscardingLongLine) {
            if (tcpLineBuffer.length() >= MAX_TCP_LINE_LENGTH) {
                tcpLineBuffer = "";
                tcpDiscardingLongLine = true;
                tcpReadOverflow = true;
            } else {
                tcpLineBuffer += character;
            }
        }
    }
}

void SimpleESPWifi::processTcpClient() {
    if (tcpServer == nullptr) {
        return;
    }

    if (!tcpClient.connected()) {
        tcpClient.stop();
        tcpLineBuffer = "";
        tcpDiscardingLongLine = false;

#if defined(ESP8266)
        WiFiClient newClient = tcpServer->available();
#else
        WiFiClient newClient = tcpServer->accept();
#endif
        if (newClient.connected()) {
            tcpClient = newClient;
        }
    }

    if (tcpClient.connected()) {
        processTcpInput();
    }
}

bool SimpleESPWifi::setMode(Mode mode) {
    switch (mode) {
        case Mode::Off:
            return WiFi.mode(WIFI_OFF);
        case Mode::Station:
            return WiFi.mode(WIFI_STA);
        case Mode::AccessPoint:
            return WiFi.mode(WIFI_AP);
        case Mode::StationAndAccessPoint:
            return WiFi.mode(WIFI_AP_STA);
    }

    return false;
}

bool SimpleESPWifi::connect(
    const char* ssid,
    const char* password,
    uint32_t timeoutMs
) {
    if (!connectAsync(ssid, password)) {
        return false;
    }
    return waitForConnection(timeoutMs);
}

bool SimpleESPWifi::connectAsync(const char* ssid, const char* password) {
    if (ssid == nullptr || ssid[0] == '\0') {
        return false;
    }

    const auto currentMode = WiFi.getMode();
    if (currentMode == WIFI_OFF) {
        WiFi.mode(WIFI_STA);
    } else if (currentMode == WIFI_AP) {
        WiFi.mode(WIFI_AP_STA);
    }
    WiFi.begin(ssid, password);
    return true;
}

bool SimpleESPWifi::waitForConnection(uint32_t timeoutMs) {
    const uint32_t startTime = millis();

    while (!isConnected()) {
        if (timeoutMs > 0 && millis() - startTime >= timeoutMs) {
            return false;
        }
        delay(50);
    }

    return true;
}

void SimpleESPWifi::disconnect() {
    WiFi.disconnect();
}

bool SimpleESPWifi::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

wl_status_t SimpleESPWifi::status() const {
    return WiFi.status();
}

void SimpleESPWifi::setAutoReconnect(bool enabled) {
    WiFi.setAutoReconnect(enabled);
}

bool SimpleESPWifi::startAP(
    const char* ssid,
    const char* password,
    uint8_t channel,
    bool hidden,
    uint8_t maxConnections
) {
    if (ssid == nullptr || ssid[0] == '\0') {
        return false;
    }

    const auto currentMode = WiFi.getMode();
    if (currentMode == WIFI_OFF || currentMode == WIFI_AP) {
        WiFi.mode(WIFI_AP);
    } else if (currentMode == WIFI_STA) {
        WiFi.mode(WIFI_AP_STA);
    }
    const bool started =
        WiFi.softAP(ssid, password, channel, hidden, maxConnections);
    if (started) {
        accessPointStarted = true;
    }
    return started;
}

void SimpleESPWifi::stopAP() {
    WiFi.softAPdisconnect(false);
    accessPointStarted = false;
}

String SimpleESPWifi::getLocalIP() const {
    return WiFi.localIP().toString();
}

String SimpleESPWifi::getAPIP() const {
    return WiFi.softAPIP().toString();
}

String SimpleESPWifi::getSSID() const {
    return WiFi.SSID();
}

String SimpleESPWifi::getMacAddress() const {
    return WiFi.macAddress();
}

int32_t SimpleESPWifi::getRSSI() const {
    return isConnected() ? WiFi.RSSI() : 0;
}

int SimpleESPWifi::scanNetworks(bool async, bool showHidden) {
    return WiFi.scanNetworks(async, showHidden);
}

int SimpleESPWifi::getScannedNetworkCount() const {
    return WiFi.scanComplete();
}

String SimpleESPWifi::getScannedSSID(int index) const {
    if (index < 0 || index >= getScannedNetworkCount()) {
        return String();
    }
    return WiFi.SSID(index);
}

int32_t SimpleESPWifi::getScannedRSSI(int index) const {
    if (index < 0 || index >= getScannedNetworkCount()) {
        return 0;
    }
    return WiFi.RSSI(index);
}

bool SimpleESPWifi::isScannedNetworkEncrypted(int index) const {
    if (index < 0 || index >= getScannedNetworkCount()) {
        return false;
    }
#if defined(ESP8266)
    return WiFi.encryptionType(index) != ENC_TYPE_NONE;
#else
    return WiFi.encryptionType(index) != WIFI_AUTH_OPEN;
#endif
}

void SimpleESPWifi::deleteScanResults() {
    WiFi.scanDelete();
}

void SimpleESPWifi::onConnect(Callback callback) {
    connectCallback = callback;
}

void SimpleESPWifi::onDisconnect(Callback callback) {
    disconnectCallback = callback;
}

void SimpleESPWifi::loop() {
    const bool connected =
        isConnected() ||
        (accessPointStarted && WiFi.softAPgetStationNum() > 0);

    if (connected && !wasConnected && connectCallback != nullptr) {
        connectCallback();
    } else if (!connected && wasConnected && disconnectCallback != nullptr) {
        disconnectCallback();
    }

    wasConnected = connected;

    processTcpClient();

    if (webServer != nullptr) {
        webServer->handleClient();
    }
}

bool SimpleESPWifi::startWebServer(uint16_t port) {
    const bool createServer = webServer == nullptr;
    if (webServer == nullptr) {
        webServer = new SimpleESPWifiWebServer(port);
        if (webServer == nullptr) {
            return false;
        }
    }

    registerDefaultHtmlRoute();

    if (createServer) {
        for (const Route& route : routes) {
            registerRoute(route);
        }
        if (notFoundHandler) {
            webServer->onNotFound(notFoundHandler);
        }
        webServer->begin();
    }

    return true;
}

bool SimpleESPWifi::startHtmlServer(const String& html, uint16_t port) {
    defaultHtmlPage = html;
    hasDefaultHtmlPage = true;
    return startWebServer(port);
}

bool SimpleESPWifi::startAPHtmlServer(
    const char* ssid,
    const char* password,
    const String& html,
    uint16_t port
) {
    if (!startAP(ssid, password)) {
        return false;
    }
    return startHtmlServer(html, port);
}

void SimpleESPWifi::stopWebServer() {
    if (webServer == nullptr) {
        return;
    }

    webServer->stop();
    delete webServer;
    webServer = nullptr;
    defaultHtmlRouteRegistered = false;
}

bool SimpleESPWifi::isWebServerRunning() const {
    return webServer != nullptr;
}

void SimpleESPWifi::handleClient() {
    if (webServer != nullptr) {
        webServer->handleClient();
    }
}

bool SimpleESPWifi::on(const char* path, RequestHandler handler) {
    return on(path, HTTP_ANY, handler);
}

bool SimpleESPWifi::on(
    const char* path,
    HTTPMethod method,
    RequestHandler handler
) {
    if (path == nullptr || !handler) {
        return false;
    }

    Route route = {String(path), method, handler};
    routes.push_back(route);

    const bool handledByDefaultRoot =
        defaultHtmlRouteRegistered &&
        route.path == "/" &&
        (route.method == HTTP_GET || route.method == HTTP_ANY);
    if (webServer != nullptr && !handledByDefaultRoot) {
        registerRoute(route);
    }

    return true;
}

void SimpleESPWifi::registerRoute(const Route& route) {
    webServer->on(route.path, route.method, route.handler);
}

void SimpleESPWifi::registerDefaultHtmlRoute() {
    if (webServer == nullptr || !hasDefaultHtmlPage || defaultHtmlRouteRegistered) {
        return;
    }

    for (const Route& route : routes) {
        if (route.path == "/" &&
            (route.method == HTTP_GET || route.method == HTTP_ANY)) {
            return;
        }
    }

    webServer->on("/", HTTP_GET, [this]() {
        for (auto route = routes.rbegin(); route != routes.rend(); ++route) {
            if (route->path == "/" &&
                (route->method == HTTP_GET || route->method == HTTP_ANY)) {
                route->handler();
                return;
            }
        }
        sendHtml(defaultHtmlPage);
    });
    defaultHtmlRouteRegistered = true;
}

void SimpleESPWifi::onNotFound(RequestHandler handler) {
    notFoundHandler = handler;
    if (webServer != nullptr) {
        webServer->onNotFound(notFoundHandler);
    }
}

void SimpleESPWifi::send(
    int statusCode,
    const char* contentType,
    const String& content
) {
    if (webServer != nullptr) {
        webServer->send(statusCode, contentType, content);
    }
}

void SimpleESPWifi::sendHtml(const String& html, int statusCode) {
    send(statusCode, "text/html; charset=utf-8", html);
}

void SimpleESPWifi::sendText(const String& text, int statusCode) {
    send(statusCode, "text/plain; charset=utf-8", text);
}

bool SimpleESPWifi::hasArg(const String& name) const {
    return webServer != nullptr && webServer->hasArg(name);
}

String SimpleESPWifi::arg(const String& name) const {
    return webServer != nullptr ? webServer->arg(name) : String();
}

String SimpleESPWifi::uri() const {
    return webServer != nullptr ? webServer->uri() : String();
}

HTTPMethod SimpleESPWifi::requestMethod() const {
    return webServer != nullptr ? webServer->method() : HTTP_ANY;
}
