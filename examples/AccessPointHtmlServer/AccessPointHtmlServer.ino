#include <SimpleESPWifi.h>

SimpleESPWifi wifi;

const char page[] = R"HTML(
<!doctype html>
<html lang="en">
  <head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP WiFi</title>
  </head>
  <body>
    <h1>Hello from SimpleESPWifi!</h1>
    <p>This page is served directly by the ESP access point.</p>
  </body>
</html>
)HTML";

void setup() {
    Serial.begin(115200);

    if (wifi.startAPHtmlServer("SimpleESPWifi", "wifi1234", page)) {
        Serial.print("Connect to SimpleESPWifi and open http://");
        Serial.println(wifi.getAPIP());
    } else {
        Serial.println("Could not start the access point");
    }
}

void loop() {
    wifi.loop();
}
