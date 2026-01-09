# ESP32 NeoPixel WS2811 Controller

Control de tiras LED NeoPixel/WS2811 mediante interfaz web integrada en el ESP32.

## 📋 Características

- **5 Efectos de iluminación animados:**
  1. 🌈 **Arcoíris** - Corrimiento continuo de colores del espectro
  2. 🔵 **Corrimiento Azul** - Efecto chase en tonos azules
  3. 🎭 **Teatro Chase** - Patrón de luces tipo marquesina
  4. 💫 **Pulso Respiración** - Fade suave tipo respiración
  5. 🚦 **Colores Alternados** - Corrimiento de 6 colores

- **1 Función especial (Efecto 6):**
  - LEDs 1-3: Azul
  - LEDs 4-6: Verde  
  - LEDs 7-9: Amarillo
  - LED 8: Apagado

- **Configuración dinámica:**
  - Número de píxeles (1-300)
  - Velocidad de animación (10-500ms)
  - Guarda configuración en EEPROM

## 🔌 Conexiones

| ESP32 Pin | Conexión |
|-----------|----------|
| GPIO 5    | Data IN de la tira LED |
| GND       | GND de la tira LED |
| (Externo) | 5V/12V para alimentar la tira |

> ⚠️ **Importante:** Alimenta la tira LED con fuente externa. No uses el 5V del ESP32 para más de 10-15 LEDs.

## 📦 Dependencias

Instalar desde el Library Manager de Arduino IDE:

```
Adafruit NeoPixel
```

## ⚙️ Configuración

1. Abre el archivo `.ino` en Arduino IDE
2. Modifica las credenciales WiFi:

```cpp
const char* ssid = "TU_SSID";           // Tu red WiFi
const char* password = "TU_PASSWORD";    // Tu contraseña
```

3. Si usas otro pin para datos, cambia:
```cpp
#define LED_PIN 5
```

## 📱 Uso

1. Sube el código al ESP32
2. Abre el Monitor Serial (115200 baud) para ver la IP asignada
3. Abre esa IP en tu navegador
4. ¡Controla tus LEDs!

### Modo Access Point

Si no puede conectar a WiFi, el ESP32 crea automáticamente:
- **Red:** `LED_Controller`
- **Contraseña:** `12345678`
- **IP:** `192.168.4.1`

## 🎨 Interfaz Web

![Interfaz](La interfaz permite:)
- Configurar número de píxeles
- Ajustar velocidad con slider
- Seleccionar efectos con un clic
- Feedback visual del efecto activo

## 📊 API Endpoints

| Endpoint | Parámetros | Descripción |
|----------|------------|-------------|
| `/` | - | Página principal |
| `/config` | `pixels`, `speed` | Cambiar configuración |
| `/effect` | `id` (0-6) | Cambiar efecto |

### Ejemplos:
```
http://192.168.1.100/config?pixels=60&speed=100
http://192.168.1.100/effect?id=1
```

## 🔧 Notas Técnicas

- **Chip soportado:** WS2811, WS2812, WS2812B, SK6812
- **Protocolo:** NEO_GRB (modificable en código si es necesario)
- **Frecuencia:** 800KHz
- **Máximo píxeles:** 300 (modificable)

## 📝 Estructura del Efecto Especial

```
LED:  1   2   3   4   5   6   7   8   9
     [AZUL   ] [VERDE  ] [AMARILLO ]
                              ↑
                           APAGADO
```

---
*Desarrollado para Tostatronic - Enero 2026*
