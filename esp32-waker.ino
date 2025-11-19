#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

// ========== CONFIGURATION WiFi ==========
const char* ssid = "SSID";           // Remplacez par votre SSID WiFi
const char* password = "PASSWORD";   // Remplacez par votre mot de passe WiFi

// ========== CONFIGURATION GPIO ==========
// CONNEXION DIRECTE (sans relais ni MOSFET)
const int POWER_PIN = 16;       // GPIO connecté au bouton POWER de la carte mère (GPIO safe au boot)
const int RESET_PIN = 17;       // GPIO connecté au bouton RESET de la carte mère (GPIO safe au boot)
const int LED_STATUS_PIN = 18;  // GPIO connecté à la LED POWER du PC (pour lire l'état)

// Durée d'appui simulé (en millisecondes)
const int POWER_PRESS_DURATION = 500;    // 500ms pour démarrer
const int POWER_HOLD_DURATION = 5000;    // 5s pour forcer l'arrêt
const int RESET_PRESS_DURATION = 500;    // 500ms pour reset

// ========== Serveur Web ==========
WebServer server(80);

// ========== Page HTML ==========
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html lang="fr">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Contrôle PC - ESP32</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }

        .container {
            background: white;
            border-radius: 20px;
            padding: 40px;
            box-shadow: 0 20px 60px rgba(0, 0, 0, 0.3);
            max-width: 500px;
            width: 100%;
        }

        h1 {
            color: #333;
            text-align: center;
            margin-bottom: 10px;
            font-size: 2em;
        }

        .subtitle {
            text-align: center;
            color: #666;
            margin-bottom: 40px;
            font-size: 0.9em;
        }

        .button-grid {
            display: grid;
            gap: 15px;
        }

        .btn {
            padding: 20px;
            border: none;
            border-radius: 12px;
            font-size: 1.1em;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.3s ease;
            color: white;
            text-transform: uppercase;
            letter-spacing: 1px;
            position: relative;
            overflow: hidden;
        }

        .btn:hover {
            transform: translateY(-2px);
            box-shadow: 0 10px 25px rgba(0, 0, 0, 0.2);
        }

        .btn:active {
            transform: translateY(0);
        }

        .btn-power {
            background: linear-gradient(135deg, #11998e 0%, #38ef7d 100%);
        }

        .btn-shutdown {
            background: linear-gradient(135deg, #f093fb 0%, #f5576c 100%);
        }

        .btn-reset {
            background: linear-gradient(135deg, #fa709a 0%, #fee140 100%);
        }

        .status {
            margin-top: 30px;
            padding: 15px;
            border-radius: 10px;
            text-align: center;
            font-weight: bold;
            display: none;
        }

        .status.success {
            background: #d4edda;
            color: #155724;
            border: 2px solid #c3e6cb;
        }

        .status.error {
            background: #f8d7da;
            color: #721c24;
            border: 2px solid #f5c6cb;
        }

        .info {
            margin-top: 30px;
            padding: 20px;
            background: #f8f9fa;
            border-radius: 10px;
            font-size: 0.85em;
            color: #666;
        }

        .info-item {
            margin: 8px 0;
            display: flex;
            justify-content: space-between;
        }

        .info-label {
            font-weight: bold;
            color: #333;
        }

        .pc-status {
            margin-top: 30px;
            padding: 20px;
            border-radius: 10px;
            text-align: center;
            font-weight: bold;
            font-size: 1.2em;
            transition: all 0.3s ease;
        }

        .pc-status.on {
            background: linear-gradient(135deg, #84fab0 0%, #8fd3f4 100%);
            color: #155724;
            border: 2px solid #28a745;
        }

        .pc-status.off {
            background: linear-gradient(135deg, #fbc2eb 0%, #a6c1ee 100%);
            color: #721c24;
            border: 2px solid #dc3545;
        }

        .status-icon {
            font-size: 1.5em;
            margin-right: 10px;
        }

        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.5; }
        }

        .btn.loading {
            animation: pulse 1.5s ease-in-out infinite;
            pointer-events: none;
        }

        @keyframes blink {
            0%, 50%, 100% { opacity: 1; }
            25%, 75% { opacity: 0.3; }
        }

        .pc-status.on .status-icon {
            animation: blink 2s ease-in-out infinite;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🖥️ Contrôle PC</h1>
        <p class="subtitle">Gestion à distance via ESP32</p>

        <div class="button-grid">
            <button class="btn btn-power" onclick="sendCommand('power')">
                ⚡ Démarrer / Allumer
            </button>

            <button class="btn btn-shutdown" onclick="sendCommand('shutdown')">
                🔌 Arrêt forcé (5s)
            </button>

            <button class="btn btn-reset" onclick="sendCommand('reset')">
                🔄 Redémarrer (Reset)
            </button>
        </div>

        <div id="status" class="status"></div>

        <div id="pc-status" class="pc-status off">
            <span class="status-icon">⚫</span>
            <span id="status-text">Vérification...</span>
        </div>

        <div class="info">
            <div class="info-item">
                <span class="info-label">Adresse IP:</span>
                <span id="ip">Chargement...</span>
            </div>
            <div class="info-item">
                <span class="info-label">État ESP32:</span>
                <span>🟢 Connecté</span>
            </div>
        </div>
    </div>

    <script>
        // Afficher l'adresse IP
        document.getElementById('ip').textContent = window.location.hostname;

        // Fonction pour mettre à jour le statut du PC
        function updatePCStatus() {
            fetch('/status')
                .then(response => response.json())
                .then(data => {
                    const pcStatusDiv = document.getElementById('pc-status');
                    const statusText = document.getElementById('status-text');
                    const statusIcon = pcStatusDiv.querySelector('.status-icon');

                    if (data.pcOn) {
                        pcStatusDiv.className = 'pc-status on';
                        statusText.textContent = 'PC ALLUMÉ';
                        statusIcon.textContent = '🟢';
                    } else {
                        pcStatusDiv.className = 'pc-status off';
                        statusText.textContent = 'PC ÉTEINT';
                        statusIcon.textContent = '⚫';
                    }
                })
                .catch(error => {
                    console.error('Erreur de récupération du statut:', error);
                    const pcStatusDiv = document.getElementById('pc-status');
                    const statusText = document.getElementById('status-text');
                    pcStatusDiv.className = 'pc-status off';
                    statusText.textContent = 'Erreur de connexion';
                });
        }

        // Mettre à jour le statut immédiatement au chargement
        updatePCStatus();

        // Mettre à jour le statut toutes les 2 secondes
        setInterval(updatePCStatus, 2000);

        function sendCommand(action) {
            const statusDiv = document.getElementById('status');
            const btn = event.target;

            // Animation de chargement
            btn.classList.add('loading');
            statusDiv.style.display = 'none';

            fetch('/' + action)
                .then(response => response.text())
                .then(data => {
                    btn.classList.remove('loading');
                    statusDiv.className = 'status success';
                    statusDiv.textContent = '✓ ' + data;
                    statusDiv.style.display = 'block';

                    // Mettre à jour le statut immédiatement après une commande
                    setTimeout(updatePCStatus, 1000);

                    setTimeout(() => {
                        statusDiv.style.display = 'none';
                    }, 3000);
                })
                .catch(error => {
                    btn.classList.remove('loading');
                    statusDiv.className = 'status error';
                    statusDiv.textContent = '✗ Erreur: ' + error;
                    statusDiv.style.display = 'block';
                });
        }
    </script>
</body>
</html>
)rawliteral";

// ========== FONCTIONS ==========

void setupPins() {
    // Configuration des sorties (pour contrôler le PC)
    pinMode(POWER_PIN, OUTPUT);
    pinMode(RESET_PIN, OUTPUT);

    // État par défaut: HIGH (pas de court-circuit)
    // IMPORTANT: Pour connexion directe, HIGH = bouton relâché, LOW = bouton pressé
    digitalWrite(POWER_PIN, HIGH);
    digitalWrite(RESET_PIN, HIGH);

    // Configuration des entrées (pour lire la LED de statut)
    pinMode(LED_STATUS_PIN, INPUT);            // LED de statut PC

    Serial.println("Pins configurés (MODE DIRECT):");
    Serial.printf("  - POWER OUT: GPIO %d\n", POWER_PIN);
    Serial.printf("  - RESET OUT: GPIO %d\n", RESET_PIN);
    Serial.printf("  - LED STATUS IN: GPIO %d\n", LED_STATUS_PIN);
    Serial.println("⚠️  ATTENTION: Mode connexion directe (sans relais)");
}

void connectWiFi() {
    Serial.println("\n=== Connexion WiFi ===");
    Serial.printf("SSID: %s\n", ssid);

    WiFi.begin(ssid, password);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n✓ WiFi connecté!");
        Serial.print("Adresse IP: ");
        Serial.println(WiFi.localIP());
        Serial.print("Force du signal: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
    } else {
        Serial.println("\n✗ Échec de connexion WiFi!");
        Serial.println("Vérifiez vos identifiants et réessayez.");
    }
}

// Simule un appui sur le bouton POWER
void pressPowerButton(int duration) {
    Serial.printf("Appui sur POWER (%dms)...\n", duration);
    digitalWrite(POWER_PIN, LOW);   // Court-circuit (bouton pressé)
    delay(duration);
    digitalWrite(POWER_PIN, HIGH);  // Ouvert (bouton relâché)
    Serial.println("✓ POWER relâché");
}

// Simule un appui sur le bouton RESET
void pressResetButton() {
    Serial.printf("Appui sur RESET (%dms)...\n", RESET_PRESS_DURATION);
    digitalWrite(RESET_PIN, LOW);
    delay(RESET_PRESS_DURATION);
    digitalWrite(RESET_PIN, HIGH);
    Serial.println("✓ RESET relâché");
}

// Lit l'état du PC via la LED POWER
bool isPCOn() {
    // Lecture depuis le côté négatif de la LED (après la LED)
    // Quand le PC est ON, la LED conduit et tire le signal vers LOW
    // Quand le PC est OFF, pas de courant, le signal reste HIGH
    return digitalRead(LED_STATUS_PIN) == LOW;
}

// ========== GESTIONNAIRES DE ROUTES ==========

void handleRoot() {
    server.send(200, "text/html", htmlPage);
    Serial.println("Page principale servie");
}

void handlePower() {
    pressPowerButton(POWER_PRESS_DURATION);
    server.send(200, "text/plain", "Commande POWER envoyée");
}

void handleShutdown() {
    pressPowerButton(POWER_HOLD_DURATION);
    server.send(200, "text/plain", "Arrêt forcé envoyé (5s)");
}

void handleReset() {
    pressResetButton();
    server.send(200, "text/plain", "Commande RESET envoyée");
}

void handleStatus() {
    bool pcOn = isPCOn();
    String json = "{\"status\":\"" + String(pcOn ? "on" : "off") + "\",\"pcOn\":" + String(pcOn ? "true" : "false") + "}";
    server.send(200, "application/json", json);
}

void handleNotFound() {
    server.send(404, "text/plain", "404: Page non trouvée");
}

void setupWebServer() {
    server.on("/", handleRoot);
    server.on("/power", handlePower);
    server.on("/shutdown", handleShutdown);
    server.on("/reset", handleReset);
    server.on("/status", handleStatus);
    server.onNotFound(handleNotFound);

    server.begin();
    Serial.println("✓ Serveur web démarré sur le port 80");
}

// ========== SETUP & LOOP ==========

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n╔════════════════════════════════╗");
    Serial.println("║   ESP32 PC Remote Control     ║");
    Serial.println("║   VERSION DIRECTE (No Relay)  ║");
    Serial.println("╚════════════════════════════════╝\n");

    setupPins();
    connectWiFi();

    if (WiFi.status() == WL_CONNECTED) {
        setupWebServer();
        Serial.println("\n╔════════════════════════════════╗");
        Serial.println("║      SYSTÈME PRÊT! ✓          ║");
        Serial.println("╚════════════════════════════════╝");
        Serial.printf("\n➜ Accédez à l'interface web: http://%s\n\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("Système en mode dégradé (WiFi non connecté)");
    }
    // Démarrer mDNS
    if (MDNS.begin("pcwaker")) {
        Serial.println("✓ mDNS démarré: http://pcwaker.local");
        MDNS.addService("http", "tcp", 80);
    } else {
        Serial.println("✗ Erreur mDNS");
    }
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        server.handleClient();
    } else {
        // Tentative de reconnexion si la connexion est perdue
        static unsigned long lastReconnect = 0;
        if (millis() - lastReconnect > 30000) { // Toutes les 30 secondes
            Serial.println("Tentative de reconnexion WiFi...");
            connectWiFi();
            lastReconnect = millis();
        }
    }

    delay(10);
}
