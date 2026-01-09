/*
 * ESP32 NeoPixel WS2811 Controller
 * Control de tiras LED mediante interfaz web
 * 
 * Autor: Jorge - Tostatronic
 * Fecha: Enero 2026
 * 
 * Características:
 * - 5 efectos de corrimiento de luces
 * - 1 función especial (secuencia azul-verde-amarillo)
 * - Configuración de número de píxeles
 * - Control de velocidad
 */

#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include <EEPROM.h>

// ==================== CONFIGURACIÓN ====================
const char* ssid = "Tostatronic";           // Cambiar por tu red WiFi
const char* password = "Jorge19951$";    // Cambiar por tu contraseña

#define LED_PIN         5                // Pin de datos para la tira LED
#define MAX_PIXELS      300              // Máximo de píxeles soportados
#define DEFAULT_PIXELS  30               // Píxeles por defecto
#define EEPROM_SIZE     8                // Bytes para guardar configuración

// ==================== VARIABLES GLOBALES ====================
Adafruit_NeoPixel* strip = nullptr;

int numPixels = DEFAULT_PIXELS;
int currentEffect = 0;                   // 0 = apagado, 1-5 = efectos, 6 = especial
int effectSpeed = 50;                    // Velocidad en ms (10-500)
int effectStep = 0;                      // Paso actual del efecto
unsigned long lastUpdate = 0;

WebServer server(80);

// ==================== PÁGINA HTML ====================
const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Control LED WS2811</title>
    <style>
        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #1a1a2e 0%, #16213e 50%, #0f3460 100%);
            min-height: 100vh;
            padding: 20px;
            color: #fff;
        }
        .container {
            max-width: 500px;
            margin: 0 auto;
        }
        h1 {
            text-align: center;
            margin-bottom: 25px;
            font-size: 1.8em;
            text-shadow: 0 0 20px rgba(0, 255, 255, 0.5);
        }
        .card {
            background: rgba(255, 255, 255, 0.1);
            backdrop-filter: blur(10px);
            border-radius: 15px;
            padding: 20px;
            margin-bottom: 15px;
            border: 1px solid rgba(255, 255, 255, 0.2);
        }
        .card h2 {
            font-size: 1.1em;
            margin-bottom: 15px;
            color: #00d9ff;
        }
        .config-row {
            display: flex;
            align-items: center;
            gap: 15px;
            margin-bottom: 10px;
        }
        .config-row label {
            flex: 1;
        }
        .config-row input[type="number"] {
            width: 80px;
            padding: 10px;
            border: none;
            border-radius: 8px;
            background: rgba(255, 255, 255, 0.2);
            color: #fff;
            font-size: 1em;
            text-align: center;
        }
        .config-row input[type="range"] {
            flex: 2;
            height: 8px;
            -webkit-appearance: none;
            background: rgba(255, 255, 255, 0.2);
            border-radius: 4px;
            outline: none;
        }
        .config-row input[type="range"]::-webkit-slider-thumb {
            -webkit-appearance: none;
            width: 20px;
            height: 20px;
            background: #00d9ff;
            border-radius: 50%;
            cursor: pointer;
        }
        .speed-value {
            min-width: 60px;
            text-align: right;
        }
        .btn-apply {
            width: 100%;
            padding: 12px;
            background: linear-gradient(135deg, #00d9ff, #0099cc);
            border: none;
            border-radius: 8px;
            color: #fff;
            font-size: 1em;
            font-weight: bold;
            cursor: pointer;
            margin-top: 10px;
            transition: transform 0.2s, box-shadow 0.2s;
        }
        .btn-apply:hover {
            transform: translateY(-2px);
            box-shadow: 0 5px 20px rgba(0, 217, 255, 0.4);
        }
        .effects-grid {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 10px;
        }
        .effect-btn {
            padding: 15px 10px;
            border: 2px solid rgba(255, 255, 255, 0.3);
            border-radius: 10px;
            background: rgba(255, 255, 255, 0.05);
            color: #fff;
            font-size: 0.9em;
            cursor: pointer;
            transition: all 0.3s;
        }
        .effect-btn:hover {
            background: rgba(255, 255, 255, 0.15);
            border-color: #00d9ff;
        }
        .effect-btn.active {
            background: rgba(0, 217, 255, 0.3);
            border-color: #00d9ff;
            box-shadow: 0 0 15px rgba(0, 217, 255, 0.5);
        }
        .effect-btn.off {
            grid-column: span 2;
            background: rgba(255, 50, 50, 0.2);
            border-color: rgba(255, 100, 100, 0.5);
        }
        .effect-btn.off:hover, .effect-btn.off.active {
            background: rgba(255, 50, 50, 0.4);
            border-color: #ff6464;
        }
        .effect-btn.special {
            grid-column: span 2;
            background: linear-gradient(90deg, rgba(0,0,255,0.3), rgba(0,255,0,0.3), rgba(255,255,0,0.3));
            border-color: rgba(255, 255, 255, 0.5);
        }
        .effect-btn.special:hover, .effect-btn.special.active {
            border-color: #fff;
            box-shadow: 0 0 20px rgba(255, 255, 255, 0.3);
        }
        .status {
            text-align: center;
            padding: 10px;
            background: rgba(0, 255, 100, 0.2);
            border-radius: 8px;
            margin-top: 15px;
            font-size: 0.9em;
        }
        .status.error {
            background: rgba(255, 50, 50, 0.2);
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>💡 Control LED WS2811</h1>
        
        <div class="card">
            <h2>⚙️ Configuración</h2>
            <div class="config-row">
                <label>Número de píxeles:</label>
                <input type="number" id="numPixels" min="1" max="300" value="%PIXELS%">
            </div>
            <div class="config-row">
                <label>Velocidad:</label>
                <input type="range" id="speedSlider" min="10" max="500" value="%SPEED%" oninput="updateSpeedLabel()">
                <span class="speed-value" id="speedLabel">%SPEED% ms</span>
            </div>
            <button class="btn-apply" onclick="applyConfig()">Aplicar Configuración</button>
        </div>
        
        <div class="card">
            <h2>🎨 Efectos de Iluminación</h2>
            <div class="effects-grid">
                <button class="effect-btn" onclick="setEffect(1)" id="eff1">🌈 Arcoíris</button>
                <button class="effect-btn" onclick="setEffect(2)" id="eff2">🔵 Corrimiento Azul</button>
                <button class="effect-btn" onclick="setEffect(3)" id="eff3">🎭 Teatro Chase</button>
                <button class="effect-btn" onclick="setEffect(4)" id="eff4">💫 Pulso Respiración</button>
                <button class="effect-btn" onclick="setEffect(5)" id="eff5">🚦 Colores Alternados</button>
                <button class="effect-btn special" onclick="setEffect(6)" id="eff6">🎯 Especial: Azul-Verde-Amarillo</button>
                <button class="effect-btn off" onclick="setEffect(0)" id="eff0">⏹️ APAGAR</button>
            </div>
        </div>
        
        <div id="statusDiv" class="status" style="display:none;"></div>
    </div>
    
    <script>
        let currentEffect = %EFFECT%;
        
        function updateSpeedLabel() {
            document.getElementById('speedLabel').textContent = document.getElementById('speedSlider').value + ' ms';
        }
        
        function updateButtons() {
            for(let i = 0; i <= 6; i++) {
                let btn = document.getElementById('eff' + i);
                if(btn) {
                    if(i === currentEffect) {
                        btn.classList.add('active');
                    } else {
                        btn.classList.remove('active');
                    }
                }
            }
        }
        
        function showStatus(msg, isError = false) {
            let div = document.getElementById('statusDiv');
            div.textContent = msg;
            div.style.display = 'block';
            div.className = isError ? 'status error' : 'status';
            setTimeout(() => { div.style.display = 'none'; }, 3000);
        }
        
        function applyConfig() {
            let pixels = document.getElementById('numPixels').value;
            let speed = document.getElementById('speedSlider').value;
            
            fetch('/config?pixels=' + pixels + '&speed=' + speed)
                .then(response => response.text())
                .then(data => {
                    showStatus('✅ Configuración aplicada: ' + pixels + ' píxeles, ' + speed + 'ms');
                })
                .catch(err => {
                    showStatus('❌ Error al aplicar configuración', true);
                });
        }
        
        function setEffect(effect) {
            fetch('/effect?id=' + effect)
                .then(response => response.text())
                .then(data => {
                    currentEffect = effect;
                    updateButtons();
                    let names = ['Apagado', 'Arcoíris', 'Corrimiento Azul', 'Teatro Chase', 'Pulso', 'Colores Alternados', 'Especial'];
                    showStatus('🎨 Efecto: ' + names[effect]);
                })
                .catch(err => {
                    showStatus('❌ Error al cambiar efecto', true);
                });
        }
        
        // Inicializar estado de botones
        updateButtons();
    </script>
</body>
</html>
)rawliteral";

// ==================== FUNCIONES DE EFECTOS ====================

// Función auxiliar: Rueda de colores (0-255)
uint32_t Wheel(byte WheelPos) {
    WheelPos = 255 - WheelPos;
    if(WheelPos < 85) {
        return strip->Color(255 - WheelPos * 3, 0, WheelPos * 3);
    }
    if(WheelPos < 170) {
        WheelPos -= 85;
        return strip->Color(0, WheelPos * 3, 255 - WheelPos * 3);
    }
    WheelPos -= 170;
    return strip->Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}

// Efecto 1: Arcoíris corrimiento
void effectRainbow() {
    for(int i = 0; i < numPixels; i++) {
        strip->setPixelColor(i, Wheel((i + effectStep) & 255));
    }
    strip->show();
    effectStep++;
    if(effectStep >= 256) effectStep = 0;
}

// Efecto 2: Corrimiento de color azul
void effectBlueChase() {
    strip->clear();
    for(int i = 0; i < numPixels; i++) {
        int brightness = (i + effectStep) % 10;
        if(brightness < 5) {
            int b = map(brightness, 0, 4, 255, 50);
            strip->setPixelColor(i, strip->Color(0, 0, b));
        }
    }
    strip->show();
    effectStep++;
    if(effectStep >= numPixels) effectStep = 0;
}

// Efecto 3: Teatro Chase
void effectTheaterChase() {
    strip->clear();
    for(int i = 0; i < numPixels; i += 3) {
        int idx = i + (effectStep % 3);
        if(idx < numPixels) {
            // Alternar colores
            uint32_t color;
            switch((effectStep / 3) % 3) {
                case 0: color = strip->Color(255, 0, 0); break;    // Rojo
                case 1: color = strip->Color(0, 255, 0); break;    // Verde
                case 2: color = strip->Color(0, 0, 255); break;    // Azul
            }
            strip->setPixelColor(idx, color);
        }
    }
    strip->show();
    effectStep++;
    if(effectStep >= 9) effectStep = 0;
}

// Efecto 4: Pulso/Respiración
void effectBreathing() {
    // Calcula brillo usando función seno para suavidad
    float breath = (exp(sin(effectStep / 50.0 * PI)) - 0.36787944) * 108.0;
    byte brightness = (byte)breath;
    
    uint32_t color = strip->Color(brightness, 0, brightness); // Morado
    for(int i = 0; i < numPixels; i++) {
        strip->setPixelColor(i, color);
    }
    strip->show();
    effectStep++;
    if(effectStep >= 100) effectStep = 0;
}

// Efecto 5: Colores alternados corrimiento
void effectAlternatingColors() {
    for(int i = 0; i < numPixels; i++) {
        int pattern = (i + effectStep) % 6;
        uint32_t color;
        switch(pattern) {
            case 0: color = strip->Color(255, 0, 0); break;      // Rojo
            case 1: color = strip->Color(255, 165, 0); break;    // Naranja
            case 2: color = strip->Color(255, 255, 0); break;    // Amarillo
            case 3: color = strip->Color(0, 255, 0); break;      // Verde
            case 4: color = strip->Color(0, 0, 255); break;      // Azul
            case 5: color = strip->Color(128, 0, 128); break;    // Morado
        }
        strip->setPixelColor(i, color);
    }
    strip->show();
    effectStep++;
    if(effectStep >= 6) effectStep = 0;
}

// Efecto 6: Especial - Azul, Verde, Amarillo (LED 8 apagado)
void effectSpecial() {
    strip->clear();
    
    // LEDs 1-3 (índices 0-2) en AZUL
    for(int i = 0; i < 3 && i < numPixels; i++) {
        strip->setPixelColor(i, strip->Color(0, 0, 255));
    }
    
    // LEDs 4-6 (índices 3-5) en VERDE
    for(int i = 3; i < 6 && i < numPixels; i++) {
        strip->setPixelColor(i, strip->Color(0, 255, 0));
    }
    
    // LEDs 7-9 (índices 6-8) en AMARILLO
    for(int i = 6; i < 9 && i < numPixels; i++) {
        strip->setPixelColor(i, strip->Color(255, 255, 0));
    }
    
    // Apagar LED 8 (índice 7)
    if(numPixels > 7) {
        strip->setPixelColor(7, strip->Color(0, 0, 0));
    }
    
    strip->show();
}

// Apagar todos los LEDs
void turnOff() {
    strip->clear();
    strip->show();
}

// ==================== FUNCIONES DE CONFIGURACIÓN ====================

void initStrip() {
    if(strip != nullptr) {
        delete strip;
    }
    strip = new Adafruit_NeoPixel(numPixels, LED_PIN, NEO_GRB + NEO_KHZ800);
    strip->begin();
    strip->setBrightness(255);
    strip->show();
}

void saveConfig() {
    EEPROM.write(0, numPixels & 0xFF);
    EEPROM.write(1, (numPixels >> 8) & 0xFF);
    EEPROM.write(2, effectSpeed & 0xFF);
    EEPROM.write(3, (effectSpeed >> 8) & 0xFF);
    EEPROM.write(4, currentEffect);
    EEPROM.commit();
}

void loadConfig() {
    int storedPixels = EEPROM.read(0) | (EEPROM.read(1) << 8);
    int storedSpeed = EEPROM.read(2) | (EEPROM.read(3) << 8);
    int storedEffect = EEPROM.read(4);
    
    // Validar valores
    if(storedPixels > 0 && storedPixels <= MAX_PIXELS) {
        numPixels = storedPixels;
    }
    if(storedSpeed >= 10 && storedSpeed <= 500) {
        effectSpeed = storedSpeed;
    }
    if(storedEffect >= 0 && storedEffect <= 6) {
        currentEffect = storedEffect;
    }
}

// ==================== HANDLERS DEL SERVIDOR WEB ====================

void handleRoot() {
    String html = String(htmlPage);
    html.replace("%PIXELS%", String(numPixels));
    html.replace("%SPEED%", String(effectSpeed));
    html.replace("%EFFECT%", String(currentEffect));
    server.send(200, "text/html", html);
}

void handleConfig() {
    if(server.hasArg("pixels")) {
        int newPixels = server.arg("pixels").toInt();
        if(newPixels > 0 && newPixels <= MAX_PIXELS) {
            numPixels = newPixels;
            initStrip();
            effectStep = 0;
        }
    }
    if(server.hasArg("speed")) {
        int newSpeed = server.arg("speed").toInt();
        if(newSpeed >= 10 && newSpeed <= 500) {
            effectSpeed = newSpeed;
        }
    }
    saveConfig();
    server.send(200, "text/plain", "OK");
}

void handleEffect() {
    if(server.hasArg("id")) {
        int newEffect = server.arg("id").toInt();
        if(newEffect >= 0 && newEffect <= 6) {
            currentEffect = newEffect;
            effectStep = 0;
            
            // Si se selecciona apagar, limpiar inmediatamente
            if(currentEffect == 0) {
                turnOff();
            }
            // Si es el efecto especial, ejecutar una vez
            if(currentEffect == 6) {
                effectSpecial();
            }
            
            saveConfig();
        }
    }
    server.send(200, "text/plain", "OK");
}

void handleNotFound() {
    server.send(404, "text/plain", "No encontrado");
}

// ==================== SETUP ====================
void setup() {
    Serial.begin(115200);
    Serial.println("\n\n=================================");
    Serial.println("ESP32 NeoPixel WS2811 Controller");
    Serial.println("=================================\n");
    
    // Inicializar EEPROM y cargar configuración
    EEPROM.begin(EEPROM_SIZE);
    loadConfig();
    
    Serial.printf("Configuración cargada:\n");
    Serial.printf("  - Píxeles: %d\n", numPixels);
    Serial.printf("  - Velocidad: %d ms\n", effectSpeed);
    Serial.printf("  - Efecto: %d\n", currentEffect);
    
    // Inicializar tira LED
    initStrip();
    Serial.println("Tira LED inicializada");
    
    // Conectar a WiFi
    Serial.printf("\nConectando a WiFi: %s", ssid);
    WiFi.begin(ssid, password);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    
    if(WiFi.status() == WL_CONNECTED) {
        Serial.println("\n\n✅ WiFi Conectado!");
        Serial.print("📡 Dirección IP: ");
        Serial.println(WiFi.localIP());
        Serial.println("\nAbre esta dirección en tu navegador para controlar los LEDs\n");
    } else {
        Serial.println("\n\n⚠️  No se pudo conectar a WiFi");
        Serial.println("Iniciando modo Access Point...");
        
        WiFi.softAP("LED_Controller", "12345678");
        Serial.print("📡 AP IP: ");
        Serial.println(WiFi.softAPIP());
        Serial.println("Conéctate a la red 'LED_Controller' con contraseña '12345678'");
    }
    
    // Configurar rutas del servidor
    server.on("/", handleRoot);
    server.on("/config", handleConfig);
    server.on("/effect", handleEffect);
    server.onNotFound(handleNotFound);
    
    // Iniciar servidor
    server.begin();
    Serial.println("🌐 Servidor web iniciado");
    Serial.println("=================================\n");
}

// ==================== LOOP PRINCIPAL ====================
void loop() {
    server.handleClient();
    
    // Ejecutar efecto si corresponde
    if(currentEffect > 0 && currentEffect < 6) {
        unsigned long currentTime = millis();
        if(currentTime - lastUpdate >= (unsigned long)effectSpeed) {
            lastUpdate = currentTime;
            
            switch(currentEffect) {
                case 1: effectRainbow(); break;
                case 2: effectBlueChase(); break;
                case 3: effectTheaterChase(); break;
                case 4: effectBreathing(); break;
                case 5: effectAlternatingColors(); break;
            }
        }
    }
    
    // El efecto 6 (especial) es estático, no necesita actualizarse constantemente
    // El efecto 0 es apagado
}
