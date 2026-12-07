# Guide Personne B : Analyse des commandes / Clients / Authentification

**Ton rôle** : le cerveau d'entrée. Tu transformes une ligne brute en commande exécutée, tu gères l'inscription des clients et les messages. Tu peux travailler **sans réseau** dès le jour 3.

**Tes parties** : classe Client, analyseur de lignes, répartiteur de commandes, commandes PASS, NICK, USER, PRIVMSG, PING, PONG, QUIT, CAP, fichier des réponses numériques.
**Tu ne touches pas** : la boucle réseau (A), la classe Channel (C).

---

## 0. Accords à prendre avec A et C (jour 1)

- Contenu d'un client (voir le guide de A) et ce que le serveur offre : envoyer une ligne, retrouver un client ou un channel, mot de passe, nom du serveur, déconnecter.
- Toutes les commandes ont la même forme : elles reçoivent le serveur, le client qui parle et la liste des paramètres.
- Tu fournis à tous un **fichier de réponses numériques** et une façon unique de fabriquer une réponse (nom du serveur, code sur trois chiffres, pseudo du destinataire ou une étoile s'il n'en a pas encore, texte). **À livrer le jour 2.**
- Codes à prévoir pour toute l'équipe : 001, 324, 331, 332, 341, 353, 366, 401, 403, 404, 411, 412, 421, 431, 432, 433, 441, 442, 443, 451, 461, 462, 464, 471, 472, 473, 475, 482.

## 1. Étapes

### Étape 1 : réponses numériques (1 h, livrer le J2)
- Définir tous les codes ci-dessus avec un nom clair.
- Fournir la fonction unique de fabrication d'une réponse, que A, B et C utiliseront.

### Étape 2 : analyseur de lignes (2 h)
Une ligne IRC a la forme : préfixe optionnel (commence par deux-points), commande, paramètres, dernier paramètre optionnel précédé de deux-points et pouvant contenir des espaces.
Tâches :
1. Détecter et mémoriser le préfixe s'il existe.
2. Lire la commande et la mettre en **majuscules**.
3. Lire les paramètres séparés par des espaces (espaces multiples tolérés).
4. Dès qu'un paramètre commence par deux-points : tout le reste de la ligne, espaces compris, forme un seul paramètre.
5. Tester **sans réseau**, avec : un message avec texte à espaces, une ligne avec préfixe, une commande en minuscules, des espaces multiples, une commande sans paramètre, une ligne vide.

### Étape 3 : répartiteur de commandes (1 h)
1. Table qui associe chaque nom de commande à sa fonction.
2. Avant l'enregistrement, n'autoriser que PASS, NICK, USER, CAP, PING, QUIT ; toute autre commande reçoit l'erreur 451.
3. Commande inconnue : erreur 421.
4. Enregistrer aussi les commandes de C (JOIN, PART, NAMES, TOPIC, KICK, INVITE, MODE). Tant que C n'a rien livré, elles pointent vers une fonction vide.

### Étape 4 : PASS, NICK, USER (3 h)
Un client est « enregistré » quand le mot de passe est validé **et** qu'il a un pseudo **et** un nom d'utilisateur. À ce moment précis, une seule fois, envoyer le message de bienvenue 001 (et 002 à 004 si ton client de référence les attend).

- **PASS** : doit venir en premier. Comparer au mot de passe du serveur. Erreurs : paramètre manquant (461), déjà enregistré (462), mauvais mot de passe (464, puis déconnexion).
- **NICK** : pseudo unique (comparaison insensible à la casse conseillée), caractères valides, ne commence pas par un chiffre ni un tiret, longueur limitée. Si le client est déjà enregistré, le changement doit être annoncé aux autres. Erreurs : vide (431), invalide (432), déjà pris (433).
- **USER** : quatre paramètres (nom, deux champs ignorés, nom réel). Erreurs : 461, 462.
- Cas à tester : l'ordre PASS puis NICK puis USER, **et** l'ordre NICK puis USER puis PASS ; un client qui n'a jamais donné le bon mot de passe ne doit jamais être enregistré.

### Étape 5 : PRIVMSG (2 h)
Tu écris la fonction en entier, pour les utilisateurs **et** les channels ; C te fournit seulement l'outil qui diffuse à tous les membres sauf l'émetteur.
1. Pas de destinataire : erreur 411. Pas de texte : 412.
2. Destinataire qui commence par # ou & : vérifier que le channel existe (403) et que l'émetteur en est membre (404), puis diffuser à tous sauf lui.
3. Sinon destinataire = pseudo : s'il n'existe pas, erreur 401 ; sinon lui envoyer le message avec l'identité complète de l'émetteur comme préfixe.
4. Prévoir plusieurs destinataires séparés par des virgules.

### Étape 6 : PING, PONG, QUIT, CAP (1 h)
- PING : répondre par un PONG avec la même valeur. PONG : ignorer.
- QUIT : demander la déconnexion avec le message d'au revoir (A et C s'occupent du reste).
- CAP : les clients modernes l'envoient au tout début. Répondre à la demande de liste par une liste vide, ignorer la fin de négociation, refuser les demandes de capacités. À valider avec le client de référence.

### Étape 7 : compatibilité client de référence (J8-10)
Connecter le vrai client (irssi, WeeChat ou HexChat) avec le mot de passe. Il doit se connecter **sans aucune erreur**. Noter toutes les commandes qu'il envoie automatiquement et vérifier que chacune reçoit une réponse correcte ou est ignorée proprement, sans jamais planter.

## 2. Calendrier

| Jours | Tâche | Livrable |
|---|---|---|
| J1-2 | Accords communs, **réponses numériques livrées** | Fichier des codes prêt |
| J3-4 | Analyseur + tests sans réseau | Analyseur validé |
| J5-7 | Répartiteur, PASS / NICK / USER | Enregistrement OK avec un faux programme de test |
| J8-10 | Branchement au serveur de A, test avec le vrai client | **Client de référence connecté** |
| J11-14 | PRIVMSG (utilisateur + channel), PING, QUIT, CAP | **Jalon : deux clients discutent** |
| J15-21 | Cas limites, changement de pseudo, aide à C sur les numériques | Plus de cas non géré |
| J22-24 | Tests croisés | Bugs corrigés |
| J25-26 | README : Description et Resources (références + usage de l'IA) | README prêt |
| J27-28 | Répétition de défense | Tu expliques tout |

## 3. Scénarios de test
- Connexion complète avec bon mot de passe : réception du 001.
- Mauvais mot de passe : 464 et pas d'enregistrement.
- Deux clients avec le même pseudo : le second reçoit 433.
- PRIVMSG sans destinataire, sans texte, vers un pseudo inconnu, vers un channel inexistant.
- Commande inconnue avant et après enregistrement.
- Message avec beaucoup d'espaces, commande en minuscules, ligne vide.

## 4. Checklist de fin
- [ ] L'analyseur gère texte à espaces, espaces multiples, ligne vide, minuscules
- [ ] On vérifie toujours le nombre de paramètres avant de les lire
- [ ] Le 001 n'est envoyé qu'une fois
- [ ] Mauvais mot de passe : jamais enregistré
- [ ] Deux clients ne peuvent pas avoir le même pseudo
- [ ] Client de référence connecté sans erreur
- [ ] Je peux expliquer l'analyseur et le répartiteur ligne par ligne
