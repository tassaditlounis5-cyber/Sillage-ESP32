# Vérification et démonstration

## Tests reproductibles

Depuis la racine du dépôt, avec Python, g++ et PlatformIO installés, dans PowerShell :

```powershell
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/access.cpp -o access.exe
.\access.exe
py -m pip install playwright
py -m playwright install chromium
py tests/interface.py
py -m platformio run
```

Les tests locaux couvrent la logique C++ et la page web. Ils ne transmettent aucun SMS. Les trames USB injectées dans le navigateur simulent l’électronique. Le workflow GitHub reprend ces vérifications.

| Scénario | Résultat attendu | Vérification |
|---|---|---|
| Code avant confirmation SMS, code rejoué ou périmé | Refus | C++ |
| PIN et OTP valides, y compris OTP avec zéro initial | Autorisation, puis délai de 15 s | C++ et interface |
| Trois erreurs | Suspension de 60 s | C++ et interface |
| Retour à zéro du compteur de temps | Délais conservés | C++ |
| Perte des trames USB | Affichage « Hors ligne » | Navigateur, simulation |
| Export CSV | Aucun PIN ou OTP saisi dans le journal | Navigateur |
| Transmission SMS et coordonnées | Vérifier sur le téléphone du propriétaire | Essai physique à effectuer |
| Coupure d’alimentation après blocage | Rouge au réveil et nouvelle minute de blocage | Essai physique à effectuer |

## Démonstration sur table

1. Vérifier d’abord le diagnostic sans numéro. Confirmer le voyant rouge au démarrage.
2. Avec la configuration privée, saisir un PIN erroné. Vérifier l’alerte et la présence d’un lien si une position récente existe.
3. Après la fin des envois, recommencer avec le PIN correct. Vérifier que le voyant reste rouge jusqu’à la saisie du code reçu sur le téléphone.
4. Chronométrer l’autorisation, puis essayer de réutiliser le code. Une nouvelle demande exige une nouvelle validation.
5. Refaire l’essai sans position GPS récente. Vérifier la mention d’indisponibilité puis le SMS complémentaire si la position revient dans les deux minutes.

## Journal et MQTT facultatif

Le navigateur conserve 100 événements en mémoire et affiche les 12 plus récents. Exporter le CSV avant de recharger la page. Les horodatages proviennent du poste. Les lignes sont marquées DEMO ou USB. Les positions réelles et les codes ne sont pas inscrits dans l’export.

Le script suivant prépare les événements pour ThingsBoard. La première commande affiche le JSON **sans envoi**. Les deux suivantes sont facultatives. Remplacer le nom d’hôte par celui de son serveur MQTT/TLS et saisir le jeton de l’appareil quand le script le demande.

```powershell
py tools/publish.py "$HOME\Downloads\sillage.csv"
py -m pip install paho-mqtt==2.1.0
py tools/publish.py "$HOME\Downloads\sillage.csv" --host mqtt.exemple.org
```

La publication est différée sur le port 8883, topic `v1/devices/me/telemetry`, QoS 1. Elle utilise les champs `event` et `mode`. Utiliser un appareil de démo distinct pour les événements fictifs. L’envoi au serveur reste à vérifier avec son propre compte.

## Fichiers à publier

Publier le contenu du dossier Sillage en conservant son arborescence. Le fichier README.md doit apparaître à la racine. Vérifier avec `git status` que le fichier local.h et le dossier .pio ne sont pas inclus. Ne pas transférer un dossier compilé par glisser-déposer sur GitHub.
