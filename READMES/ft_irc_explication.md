# ft_irc — Explication du sujet (version 11.0)

## 1. Objectif du projet

Créer **ton propre serveur IRC** (Internet Relay Chat) en **C++98**.
Tu n'écris **pas** de client : tu utilises un vrai client IRC (le « client de référence ») pour te connecter à ton serveur et le tester.

IRC est un protocole texte, sur TCP/IP, qui permet :
- des messages publics (dans des **channels**) ;
- des messages privés (entre deux utilisateurs).

> Tu ne dois **pas** faire de communication serveur-à-serveur (pas de réseau de serveurs).

---

## 2. Règles générales

| Règle | Détail |
|---|---|
| Stabilité | Le programme ne doit **jamais crasher** (même en manque de mémoire) ni quitter de façon inattendue → sinon **note = 0** |
| Makefile | Règles obligatoires : `$(NAME)`, `all`, `clean`, `fclean`, `re`. Pas de relink inutile |
| Compilation | `c++ -Wall -Wextra -Werror` |
| Standard | **C++98** (doit compiler avec `-std=c++98`) |
| Style | Préférer les fonctions C++ (`<cstring>` plutôt que `<string.h>`) |
| Librairies | **Aucune** librairie externe, **Boost interdit** |

---

## 3. Règles sur l'IA (chapitre III)

- Utiliser l'IA pour les tâches répétitives, mais **comprendre tout ce que tu rends**.
- Toujours vérifier, tester et questionner ce que l'IA génère.
- Faire relire par des pairs (peer review).
- En évaluation, tu dois pouvoir **expliquer ton code** (ex. : comment tu gères le buffering, les modes de channel…). Sinon tu échoues.

---

## 4. Partie obligatoire

### 4.1 Informations de base

| Élément | Valeur |
|---|---|
| Nom du programme | `ircserv` |
| Fichiers à rendre | `Makefile`, `*.h`, `*.hpp`, `*.cpp`, `*.tpp`, `*.ipp`, fichier de config optionnel |
| Arguments | `port` (port d'écoute), `password` (mot de passe de connexion) |
| Libft | non autorisée |

Lancement :

```bash
./ircserv <port> <password>
```

### 4.2 Fonctions externes autorisées

Tout ce qui existe en C++98, plus :

`socket`, `close`, `setsockopt`, `getsockname`, `getprotobyname`, `gethostbyname`, `getaddrinfo`, `freeaddrinfo`, `bind`, `connect`, `listen`, `accept`, `htons`, `htonl`, `ntohs`, `ntohl`, `inet_addr`, `inet_ntoa`, `inet_ntop`, `send`, `recv`, `signal`, `sigaction`, `sigemptyset`, `sigfillset`, `sigaddset`, `sigdelset`, `sigismember`, `lseek`, `fstat`, `fcntl`, `poll` (ou équivalent : `select`, `kqueue`, `epoll`).

---

## 5. Contraintes techniques (⚠️ points éliminatoires)

1. **Plusieurs clients simultanés** sans jamais bloquer le serveur.
2. **Pas de `fork()`**.
3. **Toutes les I/O sont non-bloquantes**.
4. **Un seul `poll()`** (ou équivalent) pour gérer *tout* : lecture, écriture, `listen`/`accept`, etc.
5. Tu ne dois **jamais** faire de `read/recv` ou `write/send` sur un fd **sans passer par `poll()`** → sinon **note = 0**.
6. Après un `recv/send`, **ne te base pas sur `errno`** pour décider de la suite (ex. : relire si `errno == EAGAIN`) → sinon **note = 0**.
7. Communication via **TCP/IP** (v4 ou v6).

### Spécificité macOS

`write()` se comporte différemment sur macOS, donc `fcntl()` est autorisé, **uniquement** sous cette forme :

```cpp
fcntl(fd, F_SETFL, O_NONBLOCK);
```

Aucun autre flag n'est permis.

---

## 6. Fonctionnalités à implémenter

Ton serveur avec ton client de référence doit se comporter **comme un vrai serveur IRC**. Il faut au minimum :

### Fonctionnalités de base
- **Authentification** (mot de passe du serveur → `PASS`)
- Définir un **nickname** (`NICK`)
- Définir un **username** (`USER`)
- **Rejoindre un channel** (`JOIN`)
- Envoyer / recevoir des **messages privés** (`PRIVMSG`)
- Tout message envoyé dans un channel est **retransmis à tous les autres membres** du channel
- Gérer **deux types d'utilisateurs** : **opérateurs** et **utilisateurs normaux**

### Commandes réservées aux opérateurs de channel

| Commande | Rôle |
|---|---|
| `KICK` | Éjecter un client du channel |
| `INVITE` | Inviter un client dans un channel |
| `TOPIC` | Voir ou modifier le sujet du channel |
| `MODE` | Changer les modes du channel (voir ci-dessous) |

### Modes de `MODE`

| Mode | Effet |
|---|---|
| `i` | Active/désactive le mode **invite-only** |
| `t` | Active/désactive la restriction de `TOPIC` aux opérateurs |
| `k` | Définit/supprime la **clé (mot de passe)** du channel |
| `o` | Donne/retire le **privilège opérateur** |
| `l` | Définit/supprime la **limite d'utilisateurs** du channel |

> Il faut aussi écrire du **code propre**.

---

## 7. Test des données partielles (important)

TCP ne garantit pas qu'une commande arrive d'un seul bloc. Ton serveur doit **accumuler les données reçues par client** (buffer par client) et ne traiter une commande qu'une fois la fin de ligne (`\r\n` ou `\n`) reçue.

Test avec `nc` :

```bash
$> nc -C 127.0.0.1 6667
com^Dman^Dd
$>
```

`Ctrl+D` envoie la commande en plusieurs morceaux : `com`, puis `man`, puis `d\n`. Ton serveur doit reconstruire `command` avant de l'exécuter.

Vérifie aussi : données partielles, faible bande passante, déconnexions brutales, entrées invalides, etc.

---

## 8. Exigences du README.md

À la racine du dépôt Git, **rédigé en anglais**, avec :

1. **Première ligne en italique** :
   *This project has been created as part of the 42 curriculum by `<login1>[, <login2>[, <login3>...]]`.*
2. Section **Description** : but du projet et aperçu.
3. Section **Instructions** : compilation, installation, exécution.
4. Section **Resources** : références classiques (docs, articles, tutoriels) **+ description de l'usage de l'IA** (pour quelles tâches, quelles parties du projet).

Sections supplémentaires possibles : exemples d'utilisation, liste des features, choix techniques.

---

## 9. Bonus

Évalués **uniquement si la partie obligatoire est PARFAITE** (tout fonctionne sans aucun défaut) :

- **Transfert de fichiers**
- **Un bot**

---

## 10. Rendu et évaluation

- Seul le contenu du **dépôt Git** est évalué.
- Tu peux écrire des **tests** (non rendus, non notés), utiles pendant la défense.
- Ton **client de référence** sera utilisé en évaluation.
- Une **petite modification** du projet peut t'être demandée en défense (changement de comportement mineur, quelques lignes de code, petite fonctionnalité) pour vérifier que tu comprends ton code.

---

## 11. Plan de travail conseillé

1. **Réseau de base** : socket, `setsockopt(SO_REUSEADDR)`, `bind`, `listen`, mode non-bloquant.
2. **Boucle `poll()`** unique : socket d'écoute + sockets clients, gestion de `POLLIN` / `POLLOUT`.
3. **Buffers par client** : buffer de réception (reconstruction des lignes) et buffer d'envoi (si `send` n'envoie pas tout).
4. **Parser IRC** : `[:prefix] COMMAND params [:trailing]`.
5. **Enregistrement** : `PASS`, `NICK`, `USER` + réponses numériques (001, 433, 464…).
6. **Channels** : `JOIN`, `PART`, `PRIVMSG`, `QUIT`.
7. **Commandes opérateur** : `KICK`, `INVITE`, `TOPIC`, `MODE` (`i`, `t`, `k`, `o`, `l`).
8. **Robustesse** : déconnexions, entrées invalides, signaux (`SIGINT`), pas de fuite mémoire ni de crash.
9. **Tests** avec `nc` et ton client de référence (ex. : irssi, WeeChat, HexChat).
10. **README** + **bonus** (si tout le reste est parfait).

---

## 12. Pièges classiques

- Utiliser `recv/send` hors de `poll()` → **0**.
- Tester `errno` après `recv/send` → **0**.
- Oublier de gérer les commandes coupées en plusieurs paquets.
- Ne pas gérer la déconnexion d'un client au milieu d'un channel (nettoyage des channels, opérateurs, invitations).
- Crash sur entrée malformée (ligne vide, paramètre manquant, nick déjà pris…).
- Fuites mémoire / fds non fermés.
- Ne pas respecter le format des réponses numériques IRC attendu par le client de référence.

**Références utiles** : RFC 1459, RFC 2812 (protocole IRC), documentation modern.ircdocs.horse.
