# ft_irc : guide de test manuel

Suis les sections 1 à 6 dans l'ordre, sur un serveur fraîchement lancé. Il faut
quatre terminaux : un pour le serveur et un par utilisateur. Les tests suivants
sont indépendants. Les erreurs indiquées dans la colonne « Résultat attendu »
sont volontaires : elles vérifient que le serveur refuse une action interdite.

## 1. Compiler et lancer

Dans le terminal **Serveur**, à la racine du projet :

```sh
make re
make
./ircserv 6667 secret
```

`make re` reconstruit `ircserv`. Le deuxième `make` ne doit ni recompiler ni
refaire l'édition de liens. Le serveur peut rester silencieux : laisse-le ouvert.
`6667` est le port et `secret` le mot de passe de test, pas la clé d'un salon.

Dans chacun des terminaux **Alice**, **Bob** et **Charlie**, lance :

```sh
nc 127.0.0.1 6667
```

À partir de maintenant, tape les commandes IRC **dans `nc`**, sans `/`, une ligne
à la fois. Valide avec Entrée. Les deux-points devant le dernier paramètre
permettent de conserver les espaces. Ne tape pas les réponses du serveur.

## 2. Connexion et identité

### Alice : négociation complète

| Commande | Rôle et résultat attendu |
| --- | --- |
| `JOIN #42` | Accès avant inscription refusé : `451`. Aucun salon créé. |
| `CAP LS 302` | Commence la négociation des fonctionnalités. Réponse `CAP * LS :` (liste vide). |
| `CAP LIST` | Affiche les fonctionnalités activées : liste vide. |
| `CAP REQ :multi-prefix` | Demande une fonctionnalité non proposée : `CAP * NAK :multi-prefix`. |
| `PASS secret` | Valide le mot de passe. Pas de confirmation séparée. |
| `NICK Alice` | Choisit le pseudo public. |
| `USER alice 0 * :Alice Test` | Définit le nom d'utilisateur et le nom réel. Pas encore de `001` car `CAP` est en cours. |
| `CAP END` | Termine la négociation. Un seul `001`, puis les informations du serveur jusqu'à `376`. |
| `PING :test-42` | Vérifie que le serveur répond : `:irc.local PONG irc.local :test-42`. |
| `PONG :test-42` | Accuse réception d'un ping. Aucune réponse attendue. |

### Bob et Charlie : connexion simple

Dans **Bob**, essaie d'abord un pseudo déjà pris, puis corrige-le :

```text
PASS secret
NICK alice
NICK Bob
USER bob 0 * :Bob Test
```

Attendu : `433` pour `alice` car la casse ne distingue pas les pseudos, puis
`001 Bob` après `USER`. Inutile de recommencer la connexion.

Dans **Charlie** :

```text
PASS secret
NICK Charlie
USER charlie 0 * :Charlie Test
```

Attendu : `001 Charlie`. Sans `CAP LS`, il n'y a pas besoin de `CAP END`.

## 3. Salons et messages

Attends la réponse à chaque étape avant de changer de terminal.

| Qui | Commande | Résultat attendu |
| --- | --- | --- |
| Alice | `JOIN #42` | Crée le salon. Alice reçoit `JOIN`, `331` (aucun sujet), `353` avec `@Alice`, puis `366`. `@` indique un opérateur. |
| Bob | `JOIN #42` | Alice voit Bob arriver. Bob reçoit la liste `@Alice Bob`. |
| Bob | `JOIN #42` | Pas de deuxième arrivée ni de doublon. |
| Alice | `NAMES #42` | Liste des pseudos et des opérateurs : `353`, puis `366`. |
| Bob | `WHO #42` | Une ligne `352` par membre avec identité et statut, puis `315`. |
| Alice | `PRIVMSG Bob :Bonjour Bob` | Seul Bob reçoit le message privé. |
| Bob | `NOTICE Alice :Bien reçu` | Alice reçoit la notification. Pas de réponse automatique à Bob. |
| Bob | `NOTICE Inconnu :test` | Aucune erreur renvoyée, contrairement à `PRIVMSG`. |
| Charlie | `PRIVMSG #42 :Je suis dehors` | `404` : le salon existe mais Charlie n'en est pas membre. |
| Charlie | `JOIN #42` | Alice et Bob voient son arrivée. |
| Alice | `PRIVMSG #42 :Bonjour tout le monde` | Bob et Charlie reçoivent chacun une copie. Alice ne reçoit pas d'écho du serveur. |
| Alice | `PRIVMSG Bob,Charlie :Message privé commun` | Bob et Charlie reçoivent chacun un message privé, pas un message de salon. |
| Bob | `NICK Bobby` | Les trois voient le changement de pseudo. `NAMES #42` doit afficher Bobby à la place de Bob. |
| Bob | `NICK Bob` | Rétablit le pseudo utilisé dans la suite. |
| Charlie | `PART #42 :À plus` | Tous voient le départ. Charlie reste connecté, mais n'est plus dans `#42`. |
| Bob | `PRIVMSG #42 :Test après départ` | Alice reçoit le texte. Charlie ne le reçoit plus. |

Exemple de ligne reçue par Bob lors du message collectif :

```text
:Alice!alice@127.0.0.1 PRIVMSG #42 :Bonjour tout le monde
```

`nc` affiche aussi ce que tu tapes. Ne confonds pas cette saisie locale avec
une réponse du serveur, qui commence ici par `:Alice!…` ou `:irc.local`.

## 4. Permissions et modes

Point de départ : Alice est opératrice, Bob est membre, Charlie est connecté
mais hors du salon. `MODE #42` consulte les réglages (`324`). `+` active un
mode, `-` le retire. Les changements effectifs sont annoncés aux membres.

### Vérifier les refus

Dans **Bob**, tape séparément les quatre lignes. Chacune doit répondre `482`.
Le salon ne doit pas changer et Charlie ne doit pas recevoir d'invitation.

```text
MODE #42 +i
TOPIC #42 :Non autorisé
INVITE Charlie #42
KICK #42 Alice :Test
```

### TOPIC et mode t : qui peut modifier le sujet ?

| Qui | Commande | Résultat attendu |
| --- | --- | --- |
| Alice | `MODE #42` | `324` avec `+t`, actif par défaut. |
| Alice | `TOPIC #42 :Révisions C++` | Les deux membres voient le nouveau sujet. |
| Bob | `TOPIC #42` | `332` avec le sujet. Le lire ne demande pas d'être opérateur. |
| Alice | `MODE #42 -t` | Autorise les membres à modifier le sujet. |
| Bob | `TOPIC #42 :Séance de tests` | Modification acceptée et visible chez Alice. |
| Bob | `TOPIC #42 :` | Efface le sujet. `TOPIC #42` doit maintenant renvoyer `331`. |
| Alice | `MODE #42 +t` | Rétablit la restriction. Bob doit à nouveau recevoir `482` s'il tente une modification. |

### INVITE, KICK et mode i : contrôler les entrées

| Qui | Commande | Résultat attendu |
| --- | --- | --- |
| Alice | `MODE #42 +i` | Invitation obligatoire. |
| Charlie | `JOIN #42` | `473` : invitation manquante. |
| Alice | `INVITE Charlie #42` | Alice reçoit `341`, Charlie reçoit `INVITE`. Il n'est pas encore membre. |
| Charlie | `JOIN #42` | Entrée acceptée. L'invitation est consommée. |
| Alice | `KICK #42 Charlie :Fin du test` | Tous, Charlie compris, voient l'expulsion. Charlie reste connecté. |
| Charlie | `JOIN #42` | `473` : l'ancienne invitation ne fonctionne plus. |
| Alice | `MODE #42 -i` | Retire la restriction. |
| Charlie | `JOIN #42` | Entrée sans invitation acceptée. |
| Charlie | `PART #42` | Quitte le salon pour tester la clé. |

### Modes k et l : clé et capacité

| Qui | Commande | Résultat attendu |
| --- | --- | --- |
| Alice | `MODE #42 +k orange` | Définit la clé du salon, indépendante du mot de passe du serveur. |
| Charlie | `JOIN #42` | `475` : clé manquante. |
| Charlie | `JOIN #42 pomme` | `475` : mauvaise clé. |
| Charlie | `JOIN #42 orange` | Entrée acceptée. |
| Charlie | `PART #42` | Il reste deux membres. |
| Alice | `MODE #42 -k` | Supprime la clé. |
| Alice | `MODE #42 +l 2` | Fixe la capacité à deux membres. C'est un L minuscule. |
| Charlie | `JOIN #42` | `471` : salon complet, et non `475`. |
| Alice | `MODE #42 -l` | Retire la limite. |
| Charlie | `JOIN #42` | Entrée sans clé acceptée. |

### Mode o : donner puis retirer les droits

| Qui | Commande | Résultat attendu |
| --- | --- | --- |
| Alice | `MODE #42 +o Bob` | Bob devient opérateur. |
| Charlie | `NAMES #42` | `@Alice @Bob Charlie`. |
| Bob | `TOPIC #42 :Test opérateur` | Réussit malgré `+t`. |
| Alice | `MODE #42 -o Bob` | Bob perd ses droits. |
| Bob | `TOPIC #42 :Refus attendu` | `482`. Le sujet précédent reste inchangé. |

Test combiné dans **Alice** : `MODE #42 +kl orange 3`, puis `MODE #42`.
La réponse `324` doit contenir `+tkl orange 3`. Termine par `MODE #42 -kl`
puis vérifie avec `MODE #42` qu'il ne reste que `+t`.

## 5. Erreurs à reconnaître

Ces tests se font dans **Alice**, sauf indication contraire. Après une erreur,
`PING :encore-la` doit toujours obtenir un `PONG` sur la même connexion.

| Commande | Code | Explication |
| --- | --- | --- |
| `NICK` | `431` | Aucun pseudo fourni. |
| `NICK 123abc` | `432` | Pseudo invalide. |
| `NICK Bob` | `433` | Pseudo déjà utilisé. |
| `USER alice 0 * :Autre` | `462` | Déjà enregistré. |
| `PRIVMSG` | `411` | Destinataire manquant. |
| `PRIVMSG Bob :` | `412` | Texte vide. |
| `PRIVMSG Inconnu :test` | `401` | Pseudo absent. |
| `PRIVMSG #absent :test` | `403` | Salon absent. |
| `JOIN salon` | `403` | Il faut un nom commençant par `#` ou `&`. |
| `INVITE Bob #42` | `443` | Bob est déjà membre. |
| `KICK #42` | `461` | Il manque la cible. |
| `MODE #42 +z` | `472` | Mode inconnu. |
| `MODE #42 +l 0` | `696` | Limite invalide. |
| `INCONNUE` | `421` | Commande non reconnue après inscription. |

**Mauvais mot de passe :** ouvre une nouvelle connexion `nc 127.0.0.1 6667`
et tape `PASS faux`. Attendu : `464`, puis fermeture de cette connexion.
Les trois autres utilisateurs doivent rester connectés.

## 6. Départs et nettoyage

| Qui | Commande | Résultat attendu |
| --- | --- | --- |
| Charlie | `PART #42` | Charlie quitte le salon, pas le serveur. |
| Charlie | `PART #42` | `442` : il n'est plus membre. |
| Alice | `KICK #42 Charlie` | `441` : Charlie existe mais n'est plus dans le salon. |
| Alice | `JOIN #dev` | Crée un second salon. |
| Bob | `JOIN #dev` | Partage maintenant deux salons avec Alice. |
| Alice | `QUIT :Au revoir` | Ferme sa connexion. Bob voit un seul `QUIT`, puis sa promotion sur les deux salons. |
| Bob | `NAMES #42` | `@Bob` est le seul membre. |
| Bob | `JOIN 0` | Quitte tous ses salons sans se déconnecter. Les deux salons vides sont supprimés. |
| Charlie | `JOIN #42` | Recrée un salon neuf : `@Charlie`, aucun ancien sujet (`331`). |
| Bob et Charlie | `QUIT :Fin` | Chaque client revient au terminal. Le serveur reste disponible. |

## 7. Réseau et résistance

### Commande fragmentée et coupure brutale

Ouvre deux nouvelles connexions `nc`. Pas besoin d'inscription pour `PING`.

1. Dans la première, tape `PI`, puis **Ctrl+D sans Entrée**. Tape `NG :frag`, puis Ctrl+D. Ne fais pas Ctrl+D sur une ligne vide : cela peut fermer `nc`.
2. Dans la seconde, tape `PING :autre` et valide. Elle doit recevoir `PONG` immédiatement, même si la première commande est incomplète.
3. Dans la première, tape `ment` et valide. Attendu : un seul `PONG` contenant `fragment`.
4. Recommence avec `JO` puis Ctrl+D et interromps ce `nc` avec Ctrl+C. La seconde connexion et une nouvelle connexion doivent toujours répondre à `PING :ok`.

### Client suspendu

Dans un terminal `nc`, inscris Bob comme à la section 2, puis tape `JOIN #charge`.
Suspends **ce client**, pas le serveur, avec Ctrl+Z. Dans un autre terminal,
lance cette commande shell pour envoyer 1 000 messages numérotés :

```sh
{
    printf 'PASS secret\r\nNICK Flux\r\nUSER flux 0 * :Test\r\nJOIN #charge\r\n'
    for i in {1..1000}; do
        printf 'PRIVMSG #charge :message %04d\r\n' "$i"
    done
    printf 'PING :fin\r\n'
    sleep 3
} | nc 127.0.0.1 6667
```

Sous zsh ou bash, Flux doit recevoir `PONG` avec `fin` sans attendre la reprise
de Bob. Si `nc` reste ouvert après la réponse, arrête-le avec Ctrl+C. Dans le
terminal de Bob, tape `fg` : vérifie l'ordre de `message 0001` à `message 1000`.
Ce test court vérifie la reprise, sans garantir que les tampons TCP ont saturé.
Le serveur limite sa file de sortie à 16 Mio par client.

### Arrêt et mémoire

Sur macOS, pendant que le serveur tourne, utilise `pgrep -x ircserv` puis
`leaks PID` en remplaçant `PID` par le numéro du processus testé. Recherche
`0 leaks`. Sur Linux, arrête d'abord le serveur et relance-le sous Valgrind :

```sh
valgrind --leak-check=full --track-fds=yes ./ircserv 6667 secret
```

Refais quelques connexions et déconnexions. Arrête le serveur avec Ctrl+C,
vérifie les pertes de mémoire et les sockets restantes, puis relance-le sur le
même port. Un contrôle propre sur un scénario ne garantit pas tous les cas.

## 8. Irssi et bonus

Ferme les anciennes connexions Alice et Bob. Lance `irssi` puis tape :

```text
/connect -notls 127.0.0.1 6667 secret Alice
/join #demo
```

Connecte Bob avec `nc`, inscris-le et fais-lui rejoindre `#demo`. Dans Irssi,
teste `/msg #demo Bonjour`, `/msg Bob Salut` et `/mode #demo +o Bob`.
Bob doit voir les deux messages puis pouvoir modifier le sujet. Pour rejouer
une commande brute dans Irssi, utilise par exemple `/quote MODE #demo`.

### Bot intégré

| Dans Irssi | Résultat attendu |
| --- | --- |
| `/msg HelpBot help` | Liste des commandes du bot. |
| `/msg HelpBot ping` | `Pong!` |
| `/msg HelpBot whoami` | Ton identité `pseudo!utilisateur@hôte`. |
| `/msg HelpBot echo Bonjour` | `Echo: Bonjour` |

Dans `nc`, l'équivalent est `PRIVMSG HelpBot :ping`.

### Transfert DCC

Déconnecte Bob de `nc` et reconnecte-le dans une deuxième session Irssi avec
`/connect -notls 127.0.0.1 6667 secret Bob`. Utilise un fichier de test connu.

1. Sur une même machine, règle `/set dcc_own_ip 127.0.0.1` chez les deux clients.
2. Chez Bob, indique un dossier existant distinct du dossier source avec `/set dcc_download_path /chemin/vers/reception`.
3. Chez Alice, lance `/dcc send Bob /chemin/vers/ft_irc/Makefile` en adaptant le chemin.
4. Chez Bob, attends l'offre d'Alice puis accepte avec `/dcc get Alice`.
5. Dans un terminal à la racine du projet, lance `cmp Makefile /chemin/vers/reception/Makefile`. Aucun affichage et un code de retour de `0` indiquent des fichiers identiques.

Le serveur transmet l'offre, mais les octets passent directement entre les
clients. Si l'offre arrive sans que le transfert démarre, vérifie l'adresse
DCC, le pare-feu et le dossier de réception. N'accepte pas d'offre inconnue.
