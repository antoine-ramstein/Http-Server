# 🌐 HTTPd - Serveur HTTP en C

![C](https://img.shields.io/badge/Language-C-blue.svg)
![Networking](https://img.shields.io/badge/System-Networking-green.svg)
![EPITA](https://img.shields.io/badge/School-EPITA-red.svg)

Il s'agit du développement d'un serveur web (démon HTTP) complet fonctionnant selon le protocole TCP/IP.

## 📝 Description

L'objectif principal de ce projet est de concevoir un serveur capable de traiter efficacement de multiples connexions clientes en réseau via la création et la gestion de sockets. Le code a été structuré de manière modulaire pour analyser et traiter les requêtes selon les normes strictes du web.

Les fonctionnalités et caractéristiques principales de notre implémentation sont :

- **Conformité HTTP** : Analyse et structuration des requêtes et réponses selon les normes RFC 9110 et RFC 9112.
- **Gestion réseau** : Utilisation avancée des sockets POSIX (`socket`, `bind`, `listen`, `accept`, `send`, `recv`) pour les communications TCP.
- **Serveurs Virtuels (vhosts)** : Prise en charge de configurations complexes permettant de faire tourner plusieurs serveurs simultanément, configurés via un fichier dédié.
- **Daemonization** : Capacité du serveur à s'exécuter de manière autonome en arrière-plan via la gestion avancée des processus (`fork`) et des signaux (`sigaction`).
- **Journalisation & PID** : Écriture de l'activité dans des fichiers de logs et gestion sécurisée de l'exécution avec un `pid_file`.

## 🏗️ Architecture du Projet

Le code source est modulaire et séparé pour isoler les différentes responsabilités du serveur :

- 📂 `src/` : Contient le code source principal, divisé en plusieurs sous-modules métiers (HTTP, Daemon, Serveur).
- 📂 `src/config/` : Contient la logique d'analyse (parsing) et de chargement des fichiers de configuration.
- 📄 `Makefile` : Le fichier d'orchestration situé à la racine pour automatiser la compilation du programme.

## ⚙️ Prérequis

Pour compiler et tester ce projet, votre environnement (idéalement Linux / UNIX) doit disposer des outils suivants :

- Compilateur **GCC** ou **Clang**
- **Make**
- Outils réseau basiques comme `curl` ou `nc` (Netcat) pour tester les requêtes.

Installation des dépendances (Ubuntu/Debian) :

```bash
sudo apt update
sudo apt install build-essential curl netcat-traditional
```

## 🚀 Compilation & Exécution (Makefile)

Le projet utilise un `Makefile` principal situé à la racine pour faciliter l'intégration et la compilation.

### 1. Compilation simple

Pour générer l'exécutable du serveur, exécutez la commande suivante à la racine du projet :

```bash
make
```

### 2. Lancement de la suite de tests

Si une suite de tests unitaires/fonctionnels a été configurée avec le projet, vous pouvez la lancer via :

```bash
make check
```

> **Note :** Le serveur a été éprouvé pour résister à divers scénarios réseaux (clients lents, déconnexions brutales) sans crasher.

### 3. Nettoyage du projet

Pour supprimer tous les fichiers produits par `make` lors de la compilation (`.o`, exécutables) afin de repartir sur un répertoire propre :

```bash
make clean
```

## 🖱️ Notice d'utilisation

Une fois le serveur compilé, vous pouvez le lancer en lui fournissant un fichier de configuration détaillant vos serveurs virtuels (vhosts).

### 1. Lancement du serveur

```bash
./httpd server.conf
```

### 2. Exemple de configuration (`server.conf`)

```toml
[global]
log_file = server.log
log = true
pid_file = /tmp/HTTPd.pid

[[vhosts]]
server_name = images
port = 4242
ip = 127.0.0.1
root_dir = /var/www/images
```

### 3. Requête cliente

Ouvrez un autre terminal et effectuez une requête HTTP vers votre serveur fraîchement démarré à l'aide de `curl` :

```bash
curl -v http://127.0.0.1:4242/
```

## 👥 Auteur

Projet réalisé par :

- Antoine Ramstein
