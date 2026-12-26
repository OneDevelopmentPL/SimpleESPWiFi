#include <SimpleESPWifi.h>

SimpleESPWifi wifi;

void handleStatus() {
    String response = "{\"connected\":";
    response += wifi.isConnected() ? "true" : "false";
    response += ",\"ip\":\"";
    response += wifi.getLocalIP();
    response += "\"}";
    wifi.send(200, "application/json", response);
}

void handleMessage() {
    const String message = wifi.hasArg("text")
        ? wifi.arg("text")
        : "No text parameter";
    wifi.sendText(message);
}

void handleNotFound() {
    wifi.sendText("Not found: " + wifi.uri(), 404);
}

void setup() {
    Serial.begin(115200);

    wifi.connectAsync("YourNetwork", "YourPassword");
    wifi.on("/status", HTTP_GET, handleStatus);
    wifi.on("/message", HTTP_GET, handleMessage);
    wifi.onNotFound(handleNotFound);
    wifi.startWebServer();
}

void loop() {
    wifi.loop();
}
