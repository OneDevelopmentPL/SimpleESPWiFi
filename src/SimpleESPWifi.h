#ifndef SIMPLE_ESP_WIFI_H
#define SIMPLE_ESP_WIFI_H

#include <Arduino.h>
#include <functional>
#include <vector>

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
using SimpleESPWifiWebServer = ESP8266WebServer;
#elif defined(ESP32)
#include <WiFi.h>
#include <WebServer.h>
using SimpleESPWifiWebServer = WebServer;
#else
#error "SimpleESPWifi supports ESP32 and ESP8266 boards."
#endif

class SimpleESPWifi {
public:
    using Callback = void (*)(void);
    using RequestHandler = SimpleESPWifiWebServer::THandlerFunction;

    enum class Mode {
        Off,
        Station,
        AccessPoint,
        StationAndAccessPoint
    };

    SimpleESPWifi() = default;
    ~SimpleESPWifi();

    SimpleESPWifi(const SimpleESPWifi&) = delete;
    SimpleESPWifi& operator=(const SimpleESPWifi&) = delete;

    bool begin(const char* ssid, const char* password, uint16_t tcpPort = 23);
    void end();
    int available();
    String readText();
    bool sendTcpText(const String& text);
    void clearBuffer();
    bool hasReadOverflow() const;
    void clearReadOverflow();

    bool setMode(Mode mode);
    bool connect(const char* ssid, const char* password, uint32_t timeoutMs = 15000);
    bool connectAsync(const char* ssid, const char* password);
    bool waitForConnection(uint32_t timeoutMs = 15000);
    void disconnect();
    bool isConnected() const;
    wl_status_t status() const;
    void setAutoReconnect(bool enabled);

    bool startAP(
        const char* ssid,
        const char* password = nullptr,
        uint8_t channel = 1,
        bool hidden = false,
        uint8_t maxConnections = 4
    );
    void stopAP();

    String getLocalIP() const;
    String getAPIP() const;
    String getSSID() const;
    String getMacAddress() const;
    int32_t getRSSI() const;

    int scanNetworks(bool async = false, bool showHidden = false);
    int getScannedNetworkCount() const;
    String getScannedSSID(int index) const;
    int32_t getScannedRSSI(int index) const;
    bool isScannedNetworkEncrypted(int index) const;
    void deleteScanResults();

    void onConnect(Callback callback);
    void onDisconnect(Callback callback);
    void loop();

    bool startWebServer(uint16_t port = 80);
    bool startHtmlServer(const String& html, uint16_t port = 80);
    bool startAPHtmlServer(
        const char* ssid,
        const char* password,
        const String& html,
        uint16_t port = 80
    );
    void stopWebServer();
    bool isWebServerRunning() const;
    void handleClient();

    bool on(const char* path, RequestHandler handler);
    bool on(const char* path, HTTPMethod method, RequestHandler handler);
    void onNotFound(RequestHandler handler);
    void send(int statusCode, const char* contentType, const String& content);
    void sendHtml(const String& html, int statusCode = 200);
    void sendText(const String& text, int statusCode = 200);
    bool hasArg(const String& name) const;
    String arg(const String& name) const;
    String uri() const;
    HTTPMethod requestMethod() const;

private:
    struct Route {
        String path;
        HTTPMethod method;
        RequestHandler handler;
    };

    SimpleESPWifiWebServer* webServer = nullptr;
    WiFiServer* tcpServer = nullptr;
    WiFiClient tcpClient;
    std::vector<Route> routes;
    String tcpLineBuffer;
    String tcpMessages[8];
    size_t tcpMessageHead = 0;
    size_t tcpMessageCount = 0;
    bool tcpDiscardingLongLine = false;
    bool tcpReadOverflow = false;
    RequestHandler notFoundHandler;
    String defaultHtmlPage;
    bool hasDefaultHtmlPage = false;
    bool defaultHtmlRouteRegistered = false;
    bool wasConnected = false;
    bool accessPointStarted = false;
    Callback connectCallback = nullptr;
    Callback disconnectCallback = nullptr;

    static constexpr size_t TCP_MESSAGE_QUEUE_SIZE = 8;
    static constexpr size_t MAX_TCP_LINE_LENGTH = 256;

    void processTcpClient();
    void processTcpInput();
    void registerRoute(const Route& route);
    void registerDefaultHtmlRoute();
};

#define SEND_TEXT(wifiClient, text) ((wifiClient).sendTcpText((text)))

#endif
