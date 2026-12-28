# Mise en service sur table

## 1. Identifier le matériel

La photo montre un module portant l’inscription « Pudding ». Ce seul marquage ne confirme ni un A9G, ni sa version. Lire la référence sur le module, sous la carte ou sur la facture. Si le modem ne possède pas de récepteur GPS intégré, il faudra adapter le pilote ou ajouter un GPS séparé. Le code suppose une carte ESP32 classique et un module compatible avec les commandes A9G ci-dessous.

Le tableau décrit le **profil proposé**, à ajuster dans [board.h](../include/board.h). Il ne reproduit pas un câblage vérifié. Identifier les fils hors tension. Consulter les fiches des cartes pour l’alimentation, les niveaux UART et les résistances adaptées. Ne déduire aucune tension de la photo. Rester sur une maquette de laboratoire.

| Fonction | GPIO ESP32 proposé | Rôle |
|---|---|---|
| LED rouge | 25 | Active à l’état haut, accès fermé |
| LED verte | 26 | Active à l’état haut, autorisation temporaire |
| Bouton facultatif | 27 | Contact vers GND, entrée avec rappel interne |
| RX2 | 16 | Reçoit le TX de l’interface AT du modem |
| TX2 | 17 | Envoie vers le RX de l’interface AT du modem |

Prévoir une masse de référence commune pour l’UART, les adaptations de niveaux nécessaires, une alimentation adaptée au modem et les antennes du module. Vérifier la disponibilité du réseau GSM compatible, le crédit SMS et que la SIM est prête. Le logiciel ne gère pas le PIN de la carte SIM. Le PIN personnel de Sillage est indépendant.

## 2. Compiler sans identifiants

Installer Python 3.11 et PlatformIO, puis ouvrir PowerShell dans le dossier où se trouve `platformio.ini`.

```powershell
py -m pip install platformio
py -m platformio run
py -m platformio run -t upload
py -m platformio device monitor --baud 115200 --eol LF
```

Sans configuration privée, l’accès reste fermé. Taper `DIAG` et Entrée dans le moniteur. La liaison série est à 115200 bauds. Le programme renvoie par exemple `D|CONFIG_ABSENTE|AT_OK|GPS_EN_ATTENTE`.

- **AT_EN_ATTENTE** — vérifier l’alimentation, le démarrage manuel éventuel, le port AT, la vitesse UART et les broches. Le profil utilise AT, ATE0 et AT+CMGF=1. AT_OK confirme ce dialogue, sans prouver que le réseau accepte les SMS.
- **GPS_EN_ATTENTE** — vérifier que le modèle prend en charge AT+GPS=1 et AT+GPSRD=1, puis tester sous ciel dégagé. Le pilote attend des phrases NMEA sur l’UART AT. Un modèle à sortie GNSS séparée demande une adaptation.
- **GPS_OK** — une position valide de moins de 15 secondes a été décodée. La localisation peut apparaître sur le port série. Ne pas publier le journal brut.

## 3. Activer le mode matériel

Fermer le moniteur avec Ctrl+C. Utiliser un numéro de test qui t’appartient. Une tentative réussie peut envoyer quatre SMS (tentative, code, succès, reverrouillage). Des frais sont possibles.

```powershell
py configure.py
py -m platformio run -t clean
py -m platformio run -t upload
py -m http.server 8000 --bind 127.0.0.1 --directory interface
```

Ouvrir [l’interface locale](http://127.0.0.1:8000/) avec Chrome ou Edge sur ordinateur. Cliquer sur **Connecter l’ESP32** et sélectionner le port de la carte. Attendre le diagnostic en bas de page. La demande vient du bouton sur la maquette ou du bouton de l’interface USB. En mode matériel, saisir le PIN choisi à la configuration puis l’OTP reçu sur le téléphone. Aucun code de démonstration ne donne accès à la carte.

Pour changer le PIN ou le numéro, refaire les trois premières commandes de cette section. Le script crée `include/local.h` avec le numéro, un sel et une empreinte PBKDF2-HMAC-SHA256. Garder privés ce fichier, les journaux série et les binaires compilés. Le Wi-Fi en mode station est activé pour la génération aléatoire, sans configuration de réseau dans le projet.

## 4. Limites du prototype

- L’ordinateur et le lien USB sont de confiance. Les codes sont saisis sur cet ordinateur. Le prototype n’offre aucune protection physique contre la lecture de la mémoire ou la reprogrammation.
- L’absence de confirmation du SMS contenant le code empêche l’autorisation. Une panne cellulaire peut également empêcher la remise de l’alerte. La file en mémoire contient six SMS au maximum et ne survit pas à une coupure.
- L’alerte contient une position récente ou la mention « GPS indisponible ». Plusieurs alertes rapprochées sans position partagent une seule recherche complémentaire. Le lien de carte transmet les coordonnées au service cartographique si on l’ouvre.
- Un redémarrage revient au rouge. Après trois échecs enregistrés, un redémarrage relance la minute de blocage. Débrancher l’interface ne supprime pas le délai géré sur la carte.
