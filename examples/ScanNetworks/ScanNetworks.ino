#include <SimpleESPWifi.h>

SimpleESPWifi wifi;

void setup() {
    Serial.begin(115200);
    wifi.setMode(SimpleESPWifi::Mode::Station);
    Serial.println("Scanning for WiFi networks...");

    const int count = wifi.scanNetworks();
    if (count < 0) {
        Serial.println("Scan failed");
        return;
    }

    for (int i = 0; i < count; ++i) {
        Serial.print(i + 1);
        Serial.print(": ");
        Serial.print(wifi.getScannedSSID(i));
        Serial.print(" (");
        Serial.print(wifi.getScannedRSSI(i));
        Serial.print(" dBm, ");
        Serial.print(wifi.isScannedNetworkEncrypted(i) ? "secured" : "open");
        Serial.println(")");
    }

    wifi.deleteScanResults();
}

void loop() {
}
