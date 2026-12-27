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
            if (!SEND_TEXT(wifi, "ACK:FORWARD\n")) {
                Serial.println("Blad wysylania odpowiedzi TCP");
            }
        }
        else if (command == "BACKWARD") {
            Serial.println("Jazda do tylu");
            if (!SEND_TEXT(wifi, "ACK:BACKWARD\n")) {
                Serial.println("Blad wysylania odpowiedzi TCP");
            }
        }
        else if (command == "LEFT") {
            Serial.println("Skret w lewo");
            if (!SEND_TEXT(wifi, "ACK:LEFT\n")) {
                Serial.println("Blad wysylania odpowiedzi TCP");
            }
        }
        else if (command == "RIGHT") {
            Serial.println("Skret w prawo");
            if (!SEND_TEXT(wifi, "ACK:RIGHT\n")) {
                Serial.println("Blad wysylania odpowiedzi TCP");
            }
        }
        else if (command == "STOP") {
            Serial.println("Stop");
            if (!SEND_TEXT(wifi, "ACK:STOP\n")) {
                Serial.println("Blad wysylania odpowiedzi TCP");
            }
        }
        else {
            if (!SEND_TEXT(wifi, "ERR:UNKNOWN_COMMAND\n")) {
                Serial.println("Blad wysylania odpowiedzi TCP");
            }
        }
    }
}
