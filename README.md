# ESP32 PC Remote Control

Contrôle à distance de votre PC via ESP32 avec monitoring du statut en temps réel.

## Caractéristiques

- Démarrage/arrêt du PC via interface web
- Monitoring du statut PC en temps réel (allumé/éteint)
- Arrêt forcé (appui 5 secondes)
- Reset du PC
- Interface web responsive et moderne
- Connexion directe (sans relais)
- Auto-reconnexion WiFi
- Support mDNS (accès via http://pcwaker.local)

## Matériel requis

- ESP32 (n'importe quel modèle)
- Câbles dupont
- PC avec carte mère ATX
- Bouton power physique (fortement recommandé comme solution de secours)
- LED power du boîtier (peut être branchée en parallèle avec l'ESP32)
- Optionnel: résistances de protection 220Ω-1kΩ

## Schéma de câblage

### Configuration complète avec bouton et LED physiques (RECOMMANDÉ)

```
┌─────────────────────────────────────────────────────────────────────┐
│                          ESP32                                       │
│                                                                      │
│   GPIO 16 ─────────┐                                                │
│                    │                                                 │
│   GPIO 17 ─────────┼──────┐                                         │
│                    │      │                                          │
│   GPIO 18 ─────────┼──────┼──────┐                                  │
│                    │      │      │                                   │
│   GND ─────────────┼──────┼──────┼─────┐                            │
│                    │      │      │     │                             │
└────────────────────┼──────┼──────┼─────┼─────────────────────────────┘
                     │      │      │     │
                     │      │      │     │
┌────────────────────┼──────┼──────┼─────┼─────────────────────────────┐
│                    │      │      │     │                             │
│              CARTE MÈRE PC (ATX)                                     │
│                    │      │      │     │                             │
│  ┌─────────────────┴──────┴──────┘     │    ┌──────────────┐        │
│  │  PWR_SW (Power Button)        ├─────┼────┤    Bouton    │        │
│  │  [+] ─────────────────────────┘     │    │   Physique   │        │
│  │  [-] ─────────────────────────────────────┤   (secours)  │        │
│  └──────────────────────────────────────     └──────────────┘        │
│                                                                       │
│  ┌───────────────────┐                                               │
│  │  RESET_SW (Reset) │                                               │
│  │  [+] ─────────────┼───── Connecté à GPIO 4                        │
│  │  [-] ─────────────┼───── Connecté à GND (partagé)                 │
│  └───────────────────┘                                               │
│                                                                       │
│  ┌──────────────────────┐                  ┌──────────────┐          │
│  │  PWR_LED (Power LED) ├──────────────────┤  LED Boîtier │          │
│  │  [+] ────────────────┼───── GPIO 18  +──┤   (visible)  │          │
│  │  [-] ────────────────┼───── GND      +──┤              │          │
│  └──────────────────────┘                  └──────────────┘          │
│                                                                       │
└───────────────────────────────────────────────────────────────────────┘

Notes importantes:
• Le bouton physique est en PARALLÈLE avec GPIO 2 sur PWR_SW
  → Les deux fonctionnent indépendamment comme solution de secours

• La LED du boîtier est en PARALLÈLE avec GPIO 18 sur PWR_LED
  → La LED s'allume normalement ET l'ESP32 lit l'état simultanément
  → GPIO 18 est en INPUT (lecture seule), aucune interférence
```

## Connexions détaillées

### 1. Contrôle Power (Sortie ESP32 → PC)
```
ESP32 GPIO 16 (POWER_PIN) → Carte mère PWR_SW [+]
ESP32 GND                 → Carte mère PWR_SW [-]
```
**Fonction:** Simule l'appui sur le bouton power

**Note:** GPIO 16 reste HIGH au boot, évitant un démarrage intempestif du PC.

---

### 2. Contrôle Reset (Sortie ESP32 → PC)
```
ESP32 GPIO 17 (RESET_PIN) → Carte mère RESET_SW [+]
ESP32 GND                 → Carte mère RESET_SW [-]
```
**Fonction:** Simule l'appui sur le bouton reset

**Note:** GPIO 17 reste HIGH au boot, évitant un reset intempestif.

---

### 3. LED Status (Entrée ESP32) + LED du boîtier

**Important:** Vous pouvez (et devriez) brancher la LED de votre boîtier **en série** avec l'ESP32 pour la lecture du statut. L'ESP32 lit le signal du côté négatif de la LED pour une détection fiable!

#### Schéma de câblage recommandé (lecture côté négatif de la LED):

```
Carte mère PWR_LED [+] ───────────── LED boîtier [+]

                                     LED boîtier [-] ─┬──── ESP32 GPIO 18 (lecture)
                                                      │
Carte mère PWR_LED [-] ───────────────────────────────┴──── ESP32 GND
```

#### Câblage détaillé:

1. **Carte mère PWR_LED [+]** → **LED boîtier [+]** (connexion directe)

2. **LED boîtier [-]** → Branchez DEUX fils:
   - Un fil vers **ESP32 GPIO 18**
   - Un fil vers **Carte mère PWR_LED [-]** / **ESP32 GND** (même point)

3. **Carte mère PWR_LED [-]** → **ESP32 GND** (ground commun)

**Fonctionnement:**
- ✅ La LED du boîtier s'allume/s'éteint normalement avec le PC
- ✅ L'ESP32 lit l'état sur le côté négatif de la LED (GPIO 18 en INPUT)
- ✅ Quand PC ON: la LED conduit → GPIO 18 lit LOW → ESP32 détecte "ON"
- ✅ Quand PC OFF: pas de courant → GPIO 18 lit HIGH → ESP32 détecte "OFF"
- ✅ Lecture fiable sans résistance pull-down nécessaire
- ✅ Pas besoin de choisir entre LED visible et monitoring ESP32!

**Note technique:**
- Le code lit `digitalRead(LED_STATUS_PIN) == LOW` pour détecter PC allumé
- Cette configuration évite les problèmes de courant résiduel qui peuvent fausser la lecture
- La LED doit avoir la bonne polarité: [+] vers carte mère, [-] vers ESP32/GND

---

### 4. Bouton physique en parallèle (RECOMMANDÉ - Solution de secours)

**⚠️ Important:** Il est **fortement recommandé** de brancher votre bouton power physique en parallèle avec l'ESP32. Cela vous donne une solution de secours au cas où l'ESP32 aurait un problème.

#### Schéma de câblage en parallèle:

```
                    ┌──────────── ESP32 GPIO 16
                    │
Carte mère PWR_SW [+]─┼──────────── Bouton physique [Pin 1]
                    │
                    └──────────── (connexion commune)


                    ┌──────────── ESP32 GND
                    │
Carte mère PWR_SW [-]─┼──────────── Bouton physique [Pin 2]
                    │
                    └──────────── (GND commun)
```

#### Câblage détaillé:

Sur les **pins PWR_SW de la carte mère**, connectez:
1. **Pin PWR_SW [+]** → Branchez DEUX fils:
   - Un fil vers ESP32 GPIO 16
   - Un fil vers le bouton physique

2. **Pin PWR_SW [-]** → Branchez DEUX fils:
   - Un fil vers ESP32 GND
   - Un fil vers le bouton physique

#### Avantages du câblage en parallèle:

- ✅ **Redondance:** Le bouton physique fonctionne même si l'ESP32 plante
- ✅ **Sécurité:** Vous pouvez toujours démarrer/éteindre le PC manuellement
- ✅ **Indépendance:** Les deux systèmes fonctionnent indépendamment
- ✅ **Pas d'interférence:** Aucun conflit entre le bouton et l'ESP32
- ✅ **Solution de secours:** En cas de problème WiFi, panne ESP32, bug logiciel, etc.

#### Note technique:

Le câblage en parallèle est totalement sûr car:
- Les deux créent un simple court-circuit (LOW) lorsqu'activés
- La carte mère ne fait aucune différence entre les deux sources
- C'est exactement comme avoir deux boutons power (certains boîtiers ont déjà cela)

---

## Configuration des pins

Configuration par défaut (GPIO safe au boot):

```cpp
const int POWER_PIN = 16;       // GPIO sortie pour contrôle power (safe au boot)
const int RESET_PIN = 17;       // GPIO sortie pour contrôle reset (safe au boot)
const int LED_STATUS_PIN = 18;  // GPIO entrée pour lecture LED power
```

**Note importante:** GPIO 16 et 17 sont utilisés car ils restent **HIGH pendant le boot** de l'ESP32, évitant ainsi un démarrage intempestif du PC. N'utilisez pas GPIO 0, 2, 15 qui peuvent avoir des états indéfinis au démarrage.

## Alimentation de l'ESP32

### Options d'alimentation

L'ESP32 nécessite 5V (via VIN) ou 3.3V (via 3V3). **Important:** Pour contrôler le PC à distance en tout temps, l'ESP32 doit être alimenté indépendamment du PC.

#### Option 1: Chargeur USB externe (Recommandé)
```
Chargeur 5V USB → ESP32 VIN/5V
Chargeur GND    → ESP32 GND → Carte mère GND (commun)
```
**Avantages:**
- ✅ ESP32 toujours alimenté
- ✅ Peut démarrer le PC à tout moment
- ✅ Simple et fiable

#### Option 2: USB de la carte mère
```
Carte mère USB 5V → ESP32 VIN/5V
Carte mère GND    → ESP32 GND
```
**Limitations:**
- ⚠️ Ne fonctionne QUE si le PC est allumé (USB éteints quand PC éteint)
- ⚠️ Ne peut PAS démarrer le PC à distance
- ✅ Peut activer "USB Power in Standby" dans le BIOS si disponible

**Pour activer USB en veille (si supporté):**
1. Entrer dans le BIOS/UEFI
2. Chercher: "USB Power in S5", "ErP Support" (désactiver), ou "USB Standby Power"
3. Activer l'alimentation USB en mode veille
4. Le PC doit rester branché au secteur (PSU en veille ATX)

#### Option 3: 5V Standby du PSU (Avancé)
```
PSU 5VSB (fil violet) → ESP32 VIN
PSU GND (fil noir)    → ESP32 GND → Carte mère GND
```
**Notes:**
- ✅ Toujours alimenté quand PSU branché
- ⚠️ Limité à ~2-3A
- ⚠️ Nécessite accès aux câbles PSU

### ⚠️ Important: Ground commun
Quelle que soit l'option choisie, l'ESP32 **DOIT** partager le même GND que la carte mère pour que les signaux GPIO fonctionnent correctement.

## Configuration WiFi

Modifiez vos identifiants WiFi dans le code:

```cpp
const char* ssid = "VOTRE_SSID";
const char* password = "VOTRE_MOT_DE_PASSE";
```

## Installation

1. **Installer l'environnement Arduino IDE**
   - Téléchargez Arduino IDE: https://www.arduino.cc/en/software
   - Installez le support ESP32: https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html

2. **Installer les bibliothèques requises**
   ```
   - WiFi (inclus avec ESP32)
   - WebServer (inclus avec ESP32)
   - ESPmDNS (inclus avec ESP32)
   ```

3. **Configurer le code**
   - Ouvrez `esp32-waker-direct.ino`
   - Modifiez les identifiants WiFi
   - Ajustez les GPIO si nécessaire

4. **Téléverser le code**
   - Sélectionnez votre carte ESP32
   - Sélectionnez le port COM
   - Cliquez sur "Téléverser"

5. **Câbler le matériel**
   - Suivez le schéma de câblage ci-dessus
   - Débranchez l'ESP32 et le PC avant de câbler
   - **Recommandé:** Câblez le bouton physique en parallèle (voir section 4 des connexions détaillées)
   - Vérifiez toutes les connexions

6. **Tester**
   - Alimentez l'ESP32
   - Ouvrez le moniteur série (115200 bauds)
   - Notez l'adresse IP affichée
   - Accédez à l'interface web
   - Testez le contrôle via l'interface web
   - Testez le bouton physique pour confirmer qu'il fonctionne en parallèle

## Utilisation

### Interface Web

1. **Accéder à l'interface:**
   - Via IP: `http://[ADRESSE_IP_ESP32]`
   - Via mDNS: `http://pcwaker.local`

2. **Commandes disponibles:**
   - **Démarrer / Allumer:** Appui court sur power (500ms)
   - **Arrêt forcé (5s):** Maintien du bouton power (5000ms)
   - **Redémarrer (Reset):** Appui sur reset (500ms)

3. **Statut PC:**
   - 🟢 **PC ALLUMÉ:** Affichage vert avec animation
   - ⚫ **PC ÉTEINT:** Affichage gris/rose
   - Mise à jour automatique toutes les 2 secondes

### API REST

Vous pouvez contrôler le PC via des requêtes HTTP:

```bash
# Démarrer le PC
curl http://pcwaker.local/power

# Arrêt forcé
curl http://pcwaker.local/shutdown

# Reset
curl http://pcwaker.local/reset

# Obtenir le statut
curl http://pcwaker.local/status
# Retourne: {"status":"on","pcOn":true} ou {"status":"off","pcOn":false}
```

## Dépannage

### Le statut du PC est inversé
Si le statut affiche "ÉTEINT" quand le PC est allumé (et que la LED s'allume correctement), cela signifie que vous avez branché GPIO 18 sur le côté **positif** au lieu du côté **négatif** de la LED.

**Solution:**
1. Vérifiez que GPIO 18 est branché sur **LED boîtier [-]** et PAS sur PWR_LED [+]
2. Si vous préférez lire depuis le côté positif, modifiez la fonction `isPCOn()`:

```cpp
bool isPCOn() {
    return digitalRead(LED_STATUS_PIN) == HIGH;  // Lecture depuis le côté positif
}
```

**Configuration actuelle recommandée (côté négatif):**
- GPIO 18 → LED boîtier [-]
- Code: `return digitalRead(LED_STATUS_PIN) == LOW;` ✅

**Configuration alternative (côté positif):**
- GPIO 18 → PWR_LED [+]
- Code: `return digitalRead(LED_STATUS_PIN) == HIGH;`
- ⚠️ Peut nécessiter une résistance pull-down 10kΩ pour éviter les faux positifs

### La LED du boîtier ne s'allume pas
1. **Vérifier les connexions (configuration recommandée):**
   - PWR_LED [+] → LED boîtier [+] (connexion directe)
   - LED boîtier [-] doit avoir deux fils: un vers GPIO 18 ET un vers GND/PWR_LED [-]

2. **Vérifier la polarité de la LED:**
   - Les LEDs ont une polarité: [+] et [-] doivent être respectés
   - Si la LED ne s'allume pas, essayez d'inverser les fils de la LED
   - La plupart des LEDs de boîtier ont un fil rouge (+) et un fil noir/blanc (-)

3. **Tester la LED seule:**
   - Débranchez temporairement GPIO 18
   - Branchez uniquement la LED du boîtier à la carte mère (PWR_LED [+] → LED [+], LED [-] → PWR_LED [-])
   - Si la LED fonctionne, le problème vient du câblage avec l'ESP32

4. **Tester l'ESP32 seul:**
   - Débranchez la LED du boîtier
   - Branchez GPIO 18 directement à PWR_LED (avec le code ajusté pour lire HIGH)
   - Vérifiez si l'ESP32 peut lire le statut PC correctement
   - Si oui, rebranchez la LED avec la configuration recommandée (lecture côté négatif)

5. **LED grillée:**
   - Si rien ne fonctionne, la LED est peut-être grillée
   - Testez avec un multimètre en mode diode
   - Remplacez la LED si nécessaire

### L'ESP32 ne se connecte pas au WiFi
1. Vérifiez le SSID et le mot de passe
2. Assurez-vous que le WiFi est en 2.4 GHz (ESP32 ne supporte pas 5 GHz)
3. Vérifiez la force du signal WiFi
4. Consultez le moniteur série pour les messages d'erreur

### Le PC ne démarre pas
1. Vérifiez les connexions GPIO 2 et GND
2. Testez manuellement avec un tournevis sur les pins PWR_SW
3. Vérifiez que le câble d'alimentation du PC est branché
4. Consultez le moniteur série pour voir si les commandes sont envoyées

### Le bouton physique ne fonctionne pas (câblage en parallèle)
1. **Vérifier les connexions:**
   - PWR_SW [+] doit avoir deux fils: un vers GPIO 16 ET un vers le bouton
   - PWR_SW [-] doit avoir deux fils: un vers GND ET un vers le bouton

2. **Tester le bouton seul:**
   - Débranchez temporairement l'ESP32
   - Testez si le bouton physique fonctionne seul
   - Si non, le bouton ou ses fils sont défectueux

3. **Tester l'ESP32 seul:**
   - Débranchez le bouton physique
   - Testez si l'ESP32 peut démarrer le PC via web
   - Si non, vérifiez les connexions ESP32

4. **Vérifier les interférences:**
   - Si les deux fonctionnent séparément mais pas ensemble, vérifiez:
   - Utilisez des connecteurs de qualité (pas de faux contacts)
   - Vérifiez que le GND est bien commun
   - Certaines cartes mères ont des pins PWR_SW sensibles, essayez d'inverser les polarités

### Le PC démarre tout seul au boot de l'ESP32
Si le PC démarre automatiquement quand vous branchez/redémarrez l'ESP32:

1. **Vérifiez que vous utilisez GPIO 16 et 17:**
   - Ces GPIO restent HIGH pendant le boot
   - N'utilisez PAS GPIO 0, 2, 4, 12, 13, 14, 15 qui peuvent passer à LOW au boot

2. **Si vous devez absolument utiliser GPIO 2 ou 4:**
   - Ajoutez une résistance pull-up externe de 10kΩ entre le GPIO et 3.3V
   - Cela maintient le signal HIGH même pendant le boot

3. **Solution temporaire:**
   - Déconnectez l'ESP32 avant de brancher l'alimentation du PC
   - Branchez l'ESP32 après que le PC soit stabilisé

**Recommandé:** Utilisez GPIO 16 pour POWER et GPIO 17 pour RESET (configuration par défaut du code).

### mDNS ne fonctionne pas
1. Certains routeurs bloquent mDNS
2. Utilisez l'adresse IP directement
3. Sur Windows, installez Bonjour Print Services

## Sécurité

⚠️ **Attention:** Ce projet utilise une connexion directe sans isolation. Pour un usage professionnel, considérez:
- Utiliser des optocoupleurs pour l'isolation
- Ajouter des résistances de protection
- Utiliser des relais pour une meilleure isolation
- Implémenter une authentification sur l'interface web

## Fonctionnement technique

### Mode Direct (sans relais)
- `HIGH` = Bouton relâché (circuit ouvert)
- `LOW` = Bouton pressé (circuit court-circuité)
- L'ESP32 simule un court-circuit comme le ferait un bouton physique

### Durées d'appui
- **Démarrage:** 500ms (standard ATX)
- **Arrêt forcé:** 5000ms (5 secondes)
- **Reset:** 500ms (standard ATX)

## Licence

Ce projet est open source. Utilisez-le et modifiez-le comme vous le souhaitez.

## Auteur

Créé pour le contrôle à distance de PC via ESP32.

## Contribuer

Les contributions sont les bienvenues! N'hésitez pas à:
- Signaler des bugs
- Proposer des améliorations
- Partager vos modifications

---

**Version:** 1.0
**Date:** 2025
**Plateforme:** ESP32 (Arduino Framework)
