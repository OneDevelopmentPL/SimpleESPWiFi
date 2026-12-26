#include <SimpleESPWifi.h>

SimpleESPWifi wifi;

void onConnected() {
    Serial.print("Connected. IP: ");
    Serial.println(wifi.getLocalIP());
}

void onDisconnected() {
    Serial.println("WiFi disconnected");
}

void setup() {
    Serial.begin(115200);
    wifi.onConnect(onConnected);
    wifi.onDisconnect(onDisconnected);

    // Replace these values with your network credentials.
    wifi.connectAsync("YourNetwork", "YourPassword");
}

void loop() {
    wifi.loop();
}
