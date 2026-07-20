# Firmware ESP32 — Telemetría de entradas y control de LED

Firmware para **ESP32** (framework Arduino, construido con PlatformIO) que
convierte un microcontrolador en un dispositivo IoT: lee tres tipos de entrada
física (potenciómetro, joystick y botones), transforma cada lectura en un
**evento de dominio validado**, lo envía por HTTP a un backend, y —en sentido
inverso— consulta periódicamente a ese backend el estado deseado de un LED y lo
aplica sobre el hardware.

Todo el núcleo de lógica está desacoplado del hardware mediante guardas
`#ifdef ARDUINO`, lo que permite **compilar y testear la lógica en la PC** (sin
placa) con GoogleTest.

---

## 1. Qué hace, en una frase

Lee entradas → valida y arma eventos → los publica al backend por HTTP;
y en paralelo pide al backend si el LED debe estar encendido y lo actualiza.

---

## 2. Arquitectura

El código está organizado en **capas** con responsabilidades separadas. La capa
de dominio no conoce nada de Arduino ni de red, por eso es testeable de forma
nativa.

```
┌─────────────────────────────────────────────────────────┐
│  main.cpp        Orquesta el ciclo: setup() + loop()     │
├─────────────────────────────────────────────────────────┤
│  inputs/         Lee hardware y detecta cambios           │
│    ButtonReader · JoystickReader · PotentiometerReader   │
├─────────────────────────────────────────────────────────┤
│  domain/         Modelo de negocio, agnóstico de hardware │
│    events (validación) · EventSerializer (JSON)          │
├─────────────────────────────────────────────────────────┤
│  network/        Conectividad e I/O con el backend        │
│    WifiManager · NetworkClient · TelemetryClient         │
├─────────────────────────────────────────────────────────┤
│  utils/          Logger con tags estandarizados           │
└─────────────────────────────────────────────────────────┘
```

### Flujo de datos

```mermaid
flowchart TD
    HW[Hardware: pot / joystick / botones] -->|poll| R[inputs::*Reader]
    R -->|solo si hay cambio significativo| RAW[Evento crudo]
    RAW --> D[domain::*Event::create]
    D -->|isValid == false| DROP[Descartar]
    D -->|isValid == true| S[EventSerializer → JSON]
    S --> T[TelemetryClient.sendEvent]
    T -->|POST /events + reintentos| BK[(Backend)]
    BK -.->|GET /devices/id/led| LED[NetworkClient.fetchLedState]
    LED --> PIN[digitalWrite pin LED]
```

---

## 3. El ciclo principal (`main.cpp`)

`setup()` inicializa el serie (115200 baud), configura el pin del LED, y llama
a `begin()` de cada lector y del cliente de red (que dispara la conexión Wi-Fi).

`loop()` corre cuatro tareas de forma cooperativa cada ~100 ms:

| Tarea                        | Qué hace |
| ---------------------------- | -------- |
| `handleLedPollingTask`       | Cada 3 s consulta el estado del LED al backend y lo aplica sólo si cambió. |
| `handlePotentiometerTask`    | Lee el potenciómetro; si cambió, arma y envía el evento. |
| `handleJoystickTask`         | Lee el joystick; si se movió, arma y envía el evento. |
| `handleButtonsTask`          | Detecta pulsaciones/liberaciones y envía el evento. |

Cada tarea, antes de enviar, verifica la conexión Wi-Fi (`ensureWifiConnection`)
y descarta el evento si el dispositivo está offline, dejando un log de aviso.

---

## 4. Módulos en detalle

### `inputs/` — Lectura de hardware

Cada lector expone `begin()` (configura pines) y `poll(event)` (devuelve `true`
sólo cuando hay un cambio digno de reportar; así se evita spamear al backend).

- **`PotentiometerReader`** — Lee el ADC de 12 bits (0–4095), lo normaliza a
  0–100 y emite un evento cuando la variación supera un umbral (`threshold`).
  Filtra ruido eléctrico ignorando cambios pequeños.
- **`JoystickReader`** — Lee los ejes X/Y, los normaliza al rango `[-1.0, 1.0]`
  respecto del centro (2048), aplica una **zona muerta** reescalada (evita el
  salto brusco al salir del centro) y calcula una de 8 direcciones + `CENTER`.
  Emite evento cuando el movimiento supera `moveThreshold`. Ojo con la
  convención física: empujar hacia arriba da `y < 0` → `"UP"`.
- **`ButtonReader`** — Maneja 3 botones con `INPUT_PULLUP` y **debounce por
  software** (ventana de 50 ms): descarta rebotes mecánicos y sólo reporta
  transiciones estables. `LOW` = `PRESSED`, `HIGH` = `RELEASED`.

### `domain/` — Modelo de negocio (sin hardware)

- **`events.hpp`** — Define `ButtonEvent`, `JoystickEvent` y
  `PotentiometerEvent` con un método `create(...)` que **valida** los datos y
  marca `isValid`. Reglas: el ID de botón debe ser > 0; las coordenadas del
  joystick deben caer en `[-1, 1]`; el valor crudo del potenciómetro debe estar
  en 0–4095 (y se mapea a 0–1023 de 10 bits para el backend).
- **`event_serializer.hpp`** — Convierte cada evento a JSON con ArduinoJson.
  Un evento inválido serializa `{"error":"invalid_event"}`.

### `network/` — Conectividad

- **`WifiManager`** — Conecta al Wi-Fi (timeout de ~10 s) y reintenta la
  reconexión cada 5 s cuando detecta que se cayó, con logs de estado.
- **`NetworkClient`** — Dueño del Wi-Fi y de la lectura del LED: hace
  `GET /devices/{deviceId}/led`, parsea la respuesta y devuelve un `LedState`.
- **`TelemetryClient`** — Envía eventos por `POST /events` con política de
  reintentos: hasta **3 intentos**, timeout de 2 s, backoff creciente
  (1 s × intento). Un `4xx` se considera rechazo definitivo (no reintenta); un
  `5xx` o fallo de red sí reintenta. Es `virtual` en el método de POST para que
  los tests puedan inyectar un mock sin tocar la red.

### `utils/` — Logger

`Logger::info/warning/error` imprimen al puerto serie con tags
`[INFO]` / `[WARNING]` / `[ERROR]`. El formateo está separado para poder testear
los tags de forma nativa.

---

## 5. Protocolo con el backend

**Envío de telemetría** — `POST {backendBaseUrl}/events`, cuerpo JSON:

```jsonc
// Botón
{ "deviceId": "esp32-lab-01", "eventType": "BUTTON_PRESS", "buttonCode": "A" }
// Joystick
{ "deviceId": "esp32-lab-01", "eventType": "JOYSTICK_MOVE", "joystickX": 0.42, "joystickY": -0.13 }
// Potenciómetro (valor 0-1023)
{ "deviceId": "esp32-lab-01", "eventType": "POTENTIOMETER_CHANGE", "potentiometerValue": 512 }
```

**Control del LED** — `GET {backendBaseUrl}/devices/{deviceId}/led`, respuesta
esperada:

```json
{ "enabled": true }
```

---

## 6. Hardware / Pinout

Definido en [include/appConfig.hpp](include/appConfig.hpp):

| Entrada / Salida | GPIO        | Notas |
| ---------------- | ----------- | ----- |
| LED              | 2 (builtin) | Salida digital |
| Potenciómetro    | 32 (ADC1)   | Umbral de cambio: 5 |
| Joystick X       | 34 (ADC1)   | Zona muerta 15 % |
| Joystick Y       | 35 (ADC1)   | Umbral de movimiento 0.02 |
| Botón A          | 4           | `INPUT_PULLUP`, debounce 50 ms |
| Botón B          | 5           | idem |
| Botón C          | 18          | idem |

---

## 7. Configuración

Antes de compilar, editá los valores en
[include/appConfig.hpp](include/appConfig.hpp) (SSID, contraseña, URL del backend
y `deviceId`):

```cpp
inline constexpr AppConfig CONFIG {
    "TU_SSID_AQUI",
    "TU_PASSWORD_AQUI",
    "http://IP_BACKEND:3000",
    "esp32-lab-01",
    ...
};
```

> `.env.example` documenta las variables de referencia, pero la configuración
> efectiva se toma de `appConfig.hpp` (el `.env` no está conectado al build).

---

## 8. Compilar, flashear y monitorear

Requiere [PlatformIO](https://platformio.org/).

```bash
pio run                    # compilar el firmware
pio run -t upload          # compilar y flashear a la placa
pio device monitor         # monitor serie (115200 baud)
```

---

## 9. Tests

Los tests corren de forma **nativa en la PC** (sin placa) con GoogleTest,
gracias a las guardas `#ifdef ARDUINO`:

```bash
pio test -e native_test
```

Cubren: eventos de dominio y su validación, los tres lectores de entrada
(incluido el debounce de botones), el `WifiManager`, el `TelemetryClient`
(reintentos) y el `Logger`.

---

## 10. Estructura del repositorio

```
include/
  appConfig.hpp            Configuración central (pines, credenciales, intervalos)
  domain/                  events (validación) · event_serializer (JSON)
  inputs/                  buttons · joystick · potentiometer
  network/                 wifiManager · networkClient · telemetry_client
  utils/                   logger
src/                       Implementaciones + punto de entrada (main.cpp)
test/                      Tests nativos (GoogleTest)
platformio.ini            Definición de entornos (esp32dev · native_test)
```

---

## Licencia

MIT — ver [LICENSE](LICENSE).
