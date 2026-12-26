#include <SimpleESPWifi.h>

SimpleESPWifi wifi;

void setup() {
    Serial.begin(9600);

    wifi.onConnect([]() {
        Serial.println("Polaczono!");
    });

    wifi.onDisconnect([]() {
        Serial.println("Rozlaczono!");
    });

    if (wifi.begin("ESP-Robo", "12345678")) {
        Serial.print("Polacz sie z ESP-Robo i wysylaj komendy na ");
        Serial.print(wifi.getAPIP());
        Serial.println(":23");
    } else {
        Serial.println("Nie udalo sie uruchomic WiFi/TCP");
    }
}

void loop() {
    if (wifi.available() > 0) {
        const String command = wifi.readText();

        if (command == "FORWARD") {
            Serial.println("Jazda do przodu");
        }
        else if (command == "BACKWARD") {
            Serial.println("Jazda do tylu");
        }
        else if (command == "LEFT") {
            Serial.println("Skret w lewo");
        }
        else if (command == "RIGHT") {
            Serial.println("Skret w prawo");
        }
        else if (command == "STOP") {
            Serial.println("Stop");
        }
    }
}
