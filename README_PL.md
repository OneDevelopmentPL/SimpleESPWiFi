# SimpleESPWifi

SimpleESPWifi to biblioteka Arduino do łączenia płytek ESP32 i ESP8266 z WiFi, tworzenia punktów dostępowych, skanowania sieci oraz serwowania stron HTML i własnych tras HTTP.

## Możliwości

- Łączenie z WiFi w trybie blokującym lub asynchronicznym.
- Tworzenie otwartego albo zabezpieczonego punktu dostępowego.
- Serwer TCP do odbierania komend tekstowych zakończonych nową linią.
- Serwer HTML lub własne trasy HTTP.
- Odczyt parametrów żądania oraz wysyłanie HTML, tekstu i innych typów odpowiedzi.
- Skanowanie sieci, odczyt SSID, siły sygnału i informacji o szyfrowaniu.
- Callbacki połączenia i rozłączenia.
- Metody pomocnicze do odczytu IP, adresu MAC, SSID, RSSI i stanu połączenia.
- Brak zewnętrznych zależności.

## Wymagania i instalacja

- Płytka ESP32 lub ESP8266 z zainstalowanym pakietem Arduino dla danej platformy.
- Skopiuj folder `SimpleESPWifi` do katalogu `libraries` Arduino IDE i uruchom ponownie IDE.
- Dołącz bibliotekę przez `#include <SimpleESPWifi.h>`.

Biblioteka korzysta z serwera HTTP dołączonego do wybranego core Arduino ESP (`WebServer` dla ESP32 i `ESP8266WebServer` dla ESP8266).

## Szybki start: połączenie z WiFi

```cpp
#include <SimpleESPWifi.h>

SimpleESPWifi wifi;

void setup() {
    Serial.begin(115200);

    if (wifi.connect("NazwaSieci", "HasloSieci", 15000)) {
        Serial.println(wifi.getLocalIP());
    } else {
        Serial.println("Przekroczono czas oczekiwania na polaczenie");
    }
}

void loop() {
    wifi.loop();
}
```

Użyj `connectAsync()` zamiast `connect()`, jeśli program nie powinien czekać:

```cpp
if (!wifi.connectAsync("NazwaSieci", "HasloSieci")) {
    Serial.println("SSID jest wymagane");
}
```

Wywołuj regularnie `wifi.loop()`, aby obsługiwać callbacki i serwer HTTP.

## Komendy TCP przez punkt dostępowy

`begin()` tworzy punkt dostępowy i uruchamia serwer TCP (domyślnie na porcie 23). Połącz telefon lub komputer z tą siecią, a następnie w aplikacji TCP wpisz adres IP z monitora portu szeregowego i port `23`. Każdą komendę zakończ `LF` (`\n`) lub `CRLF`.

```cpp
wifi.onConnect([]() {
    Serial.println("Polaczono!");
});
wifi.onDisconnect([]() {
    Serial.println("Rozlaczono!");
});
wifi.begin("ESP-Robo", "12345678");
```

W `loop()` `available()` zwraca liczbę kompletnych komend w kolejce i przy okazji obsługuje sieć, więc można używać go bez osobnego wywołania `wifi.loop()`:

```cpp
if (wifi.available() > 0) {
    const String command = wifi.readText();
    if (command == "FORWARD") {
        Serial.println("Jazda do przodu");
        if (!SEND_TEXT(wifi, "ACK:FORWARD\n")) {
            Serial.println("Blad wysylania odpowiedzi TCP");
        }
    }
}
```

`readText()` pobiera jedną komendę; puste linie są pomijane. Makro `SEND_TEXT(obiektWiFi, tekst)` wysyła tekst przez `sendTcpText()` do aktualnie połączonego klienta TCP i zwraca `true` tylko wtedy, gdy cały tekst został zapisany. Sprawdź wynik, aby wykryć brak klienta lub błąd zapisu. Tekst jest wysyłany dokładnie w podanej postaci, więc dodaj `\n`, jeśli aplikacja ma odebrać wiadomość zakończoną nową linią. Serwer obsługuje jednego klienta TCP naraz. Kolejka mieści 8 komend, a pojedyncza linia maksymalnie 256 bajtów. Nadmiar jest odrzucany, a `hasReadOverflow()` zgłasza przepełnienie; wyzeruj flagę przez `clearReadOverflow()`. `end()` zatrzymuje serwer i punkt dostępowy.

## Punkt dostępowy z własną stroną HTML

```cpp
const char page[] = R"HTML(
<!doctype html>
<html><body><h1>Witaj z ESP!</h1></body></html>
)HTML";

if (wifi.startAPHtmlServer("MojeESP", "wifi1234", page)) {
    Serial.println(wifi.getAPIP());
}
```

Hasło może mieć wartość `nullptr`, aby utworzyć otwartą sieć. Dla zabezpieczonego AP użyj hasła akceptowanego przez wybrany core ESP (zwykle co najmniej 8 znaków).

Do serwowania strony przez istniejące połączenie WiFi służy `startHtmlServer(html)`. Serwer bez domyślnej strony uruchamia `startWebServer()`.

## Własne trasy HTTP

```cpp
void handleStatus() {
    wifi.sendText(wifi.isConnected() ? "polaczono" : "brak polaczenia");
}

void setup() {
    wifi.on("/status", HTTP_GET, handleStatus);
    wifi.startWebServer();
}

void loop() {
    wifi.loop();
}
```

Trasy można dodawać przed uruchomieniem serwera lub po nim. Dostępne metody obejmują `on()`, `onNotFound()`, `send()`, `sendHtml()`, `sendText()`, `hasArg()`, `arg()`, `uri()` i `requestMethod()`. Serwer zatrzymuje `stopWebServer()`.

## Przegląd API

### WiFi i punkt dostępowy

- `begin(ssid, password, tcpPort = 23)` uruchamia AP i serwer TCP; `end()` je zatrzymuje.
- `available()`, `readText()`, `sendTcpText(text)`, `clearBuffer()`, `hasReadOverflow()`, `clearReadOverflow()`.
- `connect(ssid, password, timeoutMs = 15000)` łączy się i czeka maksymalnie zadany czas; `0` oznacza oczekiwanie bez limitu.
- `connectAsync(ssid, password)` rozpoczyna łączenie bez czekania i zwraca `false`, gdy SSID jest puste.
- `waitForConnection(timeoutMs = 15000)`, `disconnect()`, `isConnected()`, `status()`.
- `setMode(Mode::Off | Mode::Station | Mode::AccessPoint | Mode::StationAndAccessPoint)`.
- `setAutoReconnect(enabled)`.
- `startAP(ssid, password = nullptr, channel = 1, hidden = false, maxConnections = 4)`, `stopAP()`.
- `getLocalIP()`, `getAPIP()`, `getSSID()`, `getMacAddress()`, `getRSSI()`.

### Skanowanie sieci

- `scanNetworks(async = false, showHidden = false)` zwraca liczbę znalezionych sieci lub ujemny status skanowania zależny od core.
- `getScannedNetworkCount()`, `getScannedSSID(index)`, `getScannedRSSI(index)`, `isScannedNetworkEncrypted(index)`.
- `deleteScanResults()` zwalnia wyniki skanowania.

Przy skanowaniu asynchronicznym sprawdzaj `getScannedNetworkCount()` aż zwróci wartość nieujemną.

### Callbacki

```cpp
wifi.onConnect(onConnected);
wifi.onDisconnect(onDisconnected);
```

Callbacki są sprawdzane podczas wywołania `wifi.loop()`.
W trybie AP `onConnect` i `onDisconnect` informują o pojawieniu się pierwszego klienta i odejściu ostatniego; w trybie stacji dotyczą połączenia ESP z siecią. Metody `available()` z powyższego przykładu również wywołuje obsługę sieci.

## Przykłady

Przykłady są dostępne w Arduino IDE przez **Plik > Przykłady > SimpleESPWifi**:

- `ConnectToWiFi`
- `RobotCommands`
- `AccessPointHtmlServer`
- `CustomRoutes`
- `ScanNetworks`

## Uwagi

- Biblioteka zarządza globalnym interfejsem WiFi płytki; używaj jednej instancji `SimpleESPWifi`.
- `connect()` blokuje program do czasu połączenia lub przekroczenia timeoutu. Jeśli program ma w tym czasie wykonywać inne zadania, użyj `connectAsync()`.
- `startAP()` zachowuje aktywne połączenie stacji, a `connectAsync()` zachowuje aktywny AP. `setMode(Mode::StationAndAccessPoint)` pozwala jawnie ustawić tryb łączony.
- Biblioteka nie udostępnia TLS/HTTPS. Nie przesyłaj poufnych danych przez niezabezpieczony serwer HTTP.
