# SimpleESPWifi

SimpleESPWifi is an Arduino library for connecting ESP32 and ESP8266 boards to WiFi, creating access points, scanning nearby networks, and serving HTML pages or custom HTTP routes.

## Features

- Connect to a WiFi network synchronously or asynchronously.
- Create an open or password-protected access point.
- Receive newline-delimited text commands through a TCP server.
- Host a simple HTML page or configure custom HTTP routes.
- Read request arguments and send HTML, text, or other response types.
- Scan networks and inspect their SSID, signal strength, and encryption.
- Connection and disconnection callbacks.
- Helpers for IP addresses, MAC address, SSID, RSSI, and connection status.
- No external library dependencies.

## Requirements and installation

- An ESP32 or ESP8266 board and its Arduino core.
- In Arduino IDE, install by copying the `SimpleESPWifi` folder into your Arduino `libraries` directory, then restart the IDE.
- Include the library with `#include <SimpleESPWifi.h>`.

This library uses the web server included with the selected ESP Arduino core (`WebServer` on ESP32 and `ESP8266WebServer` on ESP8266).

## Quick start: connect to WiFi

```cpp
#include <SimpleESPWifi.h>

SimpleESPWifi wifi;

void setup() {
    Serial.begin(115200);

    if (wifi.connect("YourNetwork", "YourPassword", 15000)) {
        Serial.println(wifi.getLocalIP());
    } else {
        Serial.println("Connection timed out");
    }
}

void loop() {
    wifi.loop();
}
```

Use `connectAsync()` instead of `connect()` when the sketch should not wait for a connection:

```cpp
if (!wifi.connectAsync("YourNetwork", "YourPassword")) {
    Serial.println("SSID is required");
}
```

Call `wifi.loop()` regularly to dispatch connection callbacks and service the web server.

## TCP commands through an access point

`begin()` creates an access point and starts a TCP server (port 23 by default). Connect a phone or computer to the AP, then use a TCP client app with the IP printed to Serial and port `23`. End each command with `LF` (`\n`) or `CRLF`.

```cpp
wifi.onConnect([]() {
    Serial.println("Connected!");
});
wifi.onDisconnect([]() {
    Serial.println("Disconnected!");
});
wifi.begin("ESP-Robo", "12345678");
```

In `loop()`, `available()` returns the number of complete queued commands and also services the network, so a separate `wifi.loop()` call is not required for this pattern:

```cpp
if (wifi.available() > 0) {
    const String command = wifi.readText();
    if (command == "FORWARD") {
        Serial.println("Moving forward");
        if (!SEND_TEXT(wifi, "ACK:FORWARD\n")) {
            Serial.println("Failed to send TCP response");
        }
    }
}
```

`readText()` removes and returns one command; blank lines are ignored. The `SEND_TEXT(wifiObject, text)` macro writes text through `sendTcpText()` to the currently connected TCP client and returns `true` only if the full text was written. Check the result to detect a disconnected client or write failure. The text is sent exactly as provided, so include `\n` when the app expects a newline-terminated message. The server handles one TCP client at a time. The queue holds 8 commands and each line is limited to 256 bytes. Overflowed input is discarded and reported by `hasReadOverflow()`; clear the flag with `clearReadOverflow()`. Call `end()` to stop the TCP server and access point.

## Start an access point with an HTML page

```cpp
const char page[] = R"HTML(
<!doctype html>
<html><body><h1>Hello from ESP!</h1></body></html>
)HTML";

if (wifi.startAPHtmlServer("MyESP", "wifi1234", page)) {
    Serial.println(wifi.getAPIP());
}
```

The password can be `nullptr` to create an open access point. For a secured access point, use a password accepted by the selected ESP Arduino core (typically at least 8 characters).

For a page hosted on an existing WiFi connection, use `startHtmlServer(html)`. For a server without a default page, use `startWebServer()`.

## Custom HTTP routes

Register handlers before or after starting the server:

```cpp
void handleStatus() {
    wifi.sendText(wifi.isConnected() ? "connected" : "disconnected");
}

void setup() {
    wifi.on("/status", HTTP_GET, handleStatus);
    wifi.startWebServer();
}

void loop() {
    wifi.loop();
}
```

Routes can also inspect query or form arguments:

```cpp
void handleMessage() {
    if (wifi.hasArg("text")) {
        wifi.sendText(wifi.arg("text"));
    } else {
        wifi.sendText("Missing text", 400);
    }
}
```

Available server helpers include `on()`, `onNotFound()`, `send()`, `sendHtml()`, `sendText()`, `hasArg()`, `arg()`, `uri()`, and `requestMethod()`. Call `wifi.stopWebServer()` to stop the server.

## API overview

### WiFi station and access point

- `begin(ssid, password, tcpPort = 23)` starts an AP and TCP server; `end()` stops them.
- `available()`, `readText()`, `sendTcpText(text)`, `clearBuffer()`, `hasReadOverflow()`, `clearReadOverflow()`.
- `connect(ssid, password, timeoutMs = 15000)` connects and waits up to the timeout; `0` waits indefinitely.
- `connectAsync(ssid, password)` starts a connection without waiting and returns `false` if the SSID is empty.
- `waitForConnection(timeoutMs = 15000)`, `disconnect()`, `isConnected()`, `status()`.
- `setMode(Mode::Off | Mode::Station | Mode::AccessPoint | Mode::StationAndAccessPoint)`.
- `setAutoReconnect(enabled)`.
- `startAP(ssid, password = nullptr, channel = 1, hidden = false, maxConnections = 4)`, `stopAP()`.
- `getLocalIP()`, `getAPIP()`, `getSSID()`, `getMacAddress()`, `getRSSI()`.

### Network scanning

- `scanNetworks(async = false, showHidden = false)` returns the scan result count, or a core-specific negative scan status.
- `getScannedNetworkCount()`, `getScannedSSID(index)`, `getScannedRSSI(index)`, `isScannedNetworkEncrypted(index)`.
- `deleteScanResults()` releases stored scan results.

For asynchronous scans, poll `getScannedNetworkCount()` until it returns a non-negative result.

### Callbacks

```cpp
wifi.onConnect(onConnected);
wifi.onDisconnect(onDisconnected);
```

Callbacks are checked when `wifi.loop()` runs, so keep calling it from `loop()`.
In AP mode, `onConnect` and `onDisconnect` signal when the first client joins and the last client leaves; in station mode, they track the ESP's connection to its WiFi network. `available()` in the TCP example also services the network.

## Examples

Open these sketches from Arduino IDE's **File > Examples > SimpleESPWifi**:

- `ConnectToWiFi`
- `RobotCommands`
- `AccessPointHtmlServer`
- `CustomRoutes`
- `ScanNetworks`

## Notes

- The library is designed for a single `SimpleESPWifi` instance managing the board's global WiFi interface.
- `connect()` is blocking until connection or timeout. Prefer `connectAsync()` if other work must continue while connecting.
- `startAP()` preserves an active station connection, and `connectAsync()` preserves an active AP. Use `setMode(Mode::StationAndAccessPoint)` to select combined mode explicitly.
- This library does not provide TLS/HTTPS. Do not send sensitive credentials or data over an unencrypted HTTP server.
