# Sillage · Contrôle d’accès à un véhicule

**ESP32 · C++ · GPS · SMS · Web Serial**

Un conducteur demande le démarrage. L’ESP32 vérifie son PIN, puis envoie un code à usage unique au téléphone du propriétaire. Si le code est valide, le voyant passe au vert pendant 15 secondes. En cas de refus, le propriétaire reçoit une alerte avec la position disponible.

[Essayer la démo](#essayer-la-démo) · [Voir le prototype](docs/prototype.jpg) · [Configurer le matériel](docs/montage.md) · [Vérifier les scénarios](docs/validation.md)

![Interface Sillage en mode démonstration, véhicule verrouillé](docs/interface.png)

## Essayer la démo

Télécharger [Sillage-Demo.html](Sillage-Demo.html) avec le bouton de téléchargement du fichier sur GitHub puis l’ouvrir dans un navigateur. Cette version autonome fonctionne sans installation. Si le dépôt est déjà extrait, double-cliquer directement sur le fichier à la racine.

1. Cliquer sur **Demander le démarrage**. Saisir le PIN de démo **246810**.
2. Cliquer sur **Vérifier le PIN**. Un SMS simulé apparaît au-dessus du clavier.
3. Saisir les six chiffres, y compris les éventuels zéros au début, puis valider. Observer le voyant vert et le retour automatique au rouge.
4. Faire une nouvelle demande avec un PIN incorrect. Consulter l’alerte et exporter le journal CSV.

La démo fonctionne hors ligne avec une position fictive. En mode USB, la carte vérifie les deux facteurs et le code arrive uniquement par SMS. Le bouton de démarrage simule le contact. Il ne compte pas comme facteur d’authentification.

## Du contact à l’autorisation

| Étape | Traitement sur la carte | Résultat observable |
|---|---|---|
| Demande | Bouton facultatif ou commande USB | LED rouge, SMS de tentative |
| Connaissance | Vérification du PIN dans les 45 s | Envoi du code si le PIN est juste |
| Possession | Code à six chiffres, un essai, 90 s après confirmation du modem | LED verte pendant 15 s si le code est juste |
| Refus | Code faux ou délai de saisie dépassé | Retour au rouge et alerte SMS avec localisation si disponible |
| Protection | Trois échecs consécutifs | Blocage pendant 60 s, compteur conservé au redémarrage |

Le GPS peut mettre du temps à fournir une position. L’alerte signale alors son absence. Si une mesure récente arrive dans les deux minutes, le système tente un SMS complémentaire. Le journal distingue un envoi accepté par le modem d’une erreur de transmission.

## Organisation du code

| Fichier | Responsabilité |
|---|---|
| [access.h](include/access.h) | Transitions, délais et consommation du code |
| [main.cpp](src/main.cpp) | Vérification du PIN, génération du code, LED et port USB |
| [modem.cpp](src/modem.cpp) | Commandes AT, file SMS et lecture GPS |
| [board.h](include/board.h) | Broches proposées et débit série |
| [Sillage-Demo.html](Sillage-Demo.html) | Application autonome à présenter sans installation |
| [index.html](interface/index.html) | Interface de développement avec illustration intégrée |
| [app.js](interface/app.js) | Clavier, simulation, liaison USB et journal |
| [publish.py](tools/publish.py) | Publication MQTT facultative du CSV en différé |

## Prototype

<img src="docs/prototype.jpg" width="300" alt="Photo du prototype sur plaque avec une carte ESP32, deux LED et un module Pudding">

Le profil proposé suppose une ESP32 DevKit et un modem A9G Pudding. La référence exacte et les connexions sont à confirmer sur le montage photographié. La photo documente le prototype physique. Le programme de ce dépôt doit encore être essayé sur ce matériel.

**Usage pédagogique sur table.** Les LED représentent le démarrage. Aucune sortie ne commande le moteur, le démarreur ou les circuits d’un véhicule réel. Les données de la liaison USB sont lisibles par l’ordinateur connecté. Utiliser une machine de confiance et une SIM de test.

**Tassadit Lounis** · Projet 2 · Informatique, spécialité Réseaux · Université Mouloud Mammeri de Tizi-Ouzou
