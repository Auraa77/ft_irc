# Guide Personne C : Channels / Opérateurs

**Ton rôle** : tout ce qui concerne les salons : rejoindre, quitter, relayer, et les commandes réservées aux opérateurs. La classe Channel est indépendante du réseau : tu peux la construire et la tester seule dès le jour 3.

**Tes parties** : classe Channel, commandes JOIN, PART, NAMES, TOPIC, KICK, INVITE, MODE, fonction de nettoyage à la déconnexion.
**Tu ne touches pas** : la boucle réseau (A), l'analyse des commandes, l'authentification et PRIVMSG (B).
**Tu utilises** : la fabrication de réponses numériques (B) et l'envoi d'une ligne à un client (A).

---

## 0. Accords à prendre avec A et B (jour 1)

Ce que doit offrir la classe Channel (à figer ensemble) :
- savoir si un client est membre, s'il est opérateur ;
- ajouter un membre (le premier devient opérateur), retirer un membre (aussi des opérateurs et des invités) ;
- dire si le channel est vide, combien de membres, retrouver un membre par pseudo ;
- **diffuser une ligne à tous les membres sauf éventuellement un** (B s'en sert pour PRIVMSG : à livrer **en premier**, J3) ;
- stocker : sujet, mode invitation seule, mode sujet réservé aux opérateurs, clé, limite d'utilisateurs, liste d'invités ;
- produire la description des modes actifs.

Tu fournis aussi à A la fonction de nettoyage appelée à chaque déconnexion d'un client.

## 1. Étapes

### Étape 1 : classe Channel (J3-4, 3 h)
1. Garder les membres dans l'ordre d'arrivée, les opérateurs et les invités à part.
2. Le premier membre d'un channel vide devient opérateur.
3. Quand un membre part, le retirer partout (membres, opérateurs, invités). Bonne pratique : si plus aucun opérateur mais des membres restent, promouvoir le plus ancien.
4. La diffusion saute l'émetteur quand on le demande.
5. Tester avec un petit programme de test et de faux clients, sans réseau.

### Étape 2 : JOIN (J5-7, 3 h)
Pour un channel existant, vérifier dans cet ordre :
1. Paramètre manquant : 461. Nom invalide (doit commencer par # ou &, sans espace ni virgule) : 403.
2. Déjà membre : ignorer.
3. Mode invitation seule et client non invité : 473.
4. Mode clé et mauvaise clé : 475.
5. Mode limite et channel plein : 471.

Si tout passe : ajouter le membre, le retirer des invités, puis
- annoncer l'arrivée à **tous les membres, nouveau compris** ;
- envoyer au nouveau le sujet (332) ou l'absence de sujet (331) ;
- lui envoyer la liste des membres (353, opérateurs marqués) puis la fin de liste (366).

Channel inexistant : le créer, le créateur devient opérateur, mêmes réponses. Gérer aussi plusieurs channels et plusieurs clés dans la même commande.

### Étape 3 : PART, NAMES, nettoyage (J8-10, 2 h)
- **PART** : erreurs 403 (inconnu) et 442 (pas membre). Annoncer le départ à tous **avant** de retirer le membre. Supprimer le channel s'il devient vide.
- **NAMES** : renvoyer liste (353) et fin (366).
- **Nettoyage à la déconnexion** : pour chaque channel du client, annoncer son départ aux **autres**, le retirer, supprimer le channel s'il est vide. Piège : on modifie les channels pendant qu'on les parcourt ; commence par relever la liste des channels concernés, puis agis.

### Étape 4 : TOPIC (J15-16, 1 h)
1. Erreurs 403 et 442 comme ci-dessus.
2. Sans nouveau texte : afficher le sujet (332) ou son absence (331).
3. Avec nouveau texte : si le mode « sujet réservé » est actif et que le client n'est pas opérateur, erreur 482 ; sinon changer le sujet et l'annoncer à tous.
4. Un texte vide efface le sujet.

### Étape 5 : KICK (J16-17, 1,5 h)
1. Erreurs : paramètre manquant (461), channel inconnu (403), celui qui expulse n'est pas dans le channel (442) ou n'est pas opérateur (482), pseudo inconnu (401), cible absente du channel (441).
2. Annoncer l'expulsion à **tous les membres, cible comprise**, avec la raison éventuelle, **puis** retirer la cible.
3. Supprimer le channel s'il devient vide.

### Étape 6 : INVITE (J17-18, 1 h)
1. Erreurs : 461 ; pseudo inconnu (401) ; l'invitant n'est pas dans le channel (442) ou pas opérateur (482) ; la cible est déjà dedans (443).
2. Ajouter la cible à la liste des invités.
3. Confirmer à l'invitant (341) et prévenir la cible de l'invitation.
4. Le sujet demande une commande d'opérateur : toujours exiger le statut d'opérateur.

### Étape 7 : MODE (J19-21, 4 h) : la plus longue
- **Sans paramètre de mode** : afficher les modes actifs (324) ; ne montrer la clé qu'aux membres.
- **Avec modes** : réservé aux opérateurs (482) ; erreurs 403 et 442 comme avant.
- Parcourir la chaîne de modes **caractère par caractère**, en mémorisant le signe courant (ajout ou retrait) et la position dans la liste des paramètres.

| Mode | Ajout | Retrait | Paramètre |
|---|---|---|---|
| i | channel sur invitation | retour en accès libre | non |
| t | sujet réservé aux opérateurs | sujet libre | non |
| k | définir la clé (461 si absente) | supprimer la clé | oui à l'ajout, non au retrait |
| o | donner le statut d'opérateur (cible membre : sinon 441 ou 401) | le retirer | oui |
| l | définir la limite (refuser valeur nulle, négative ou non numérique) | supprimer la limite | oui à l'ajout, non au retrait |
| autre | erreur 472 | | |

- Exemple de logique : plusieurs modes dans une seule commande consomment les paramètres **dans l'ordre**.
- À la fin, annoncer à tous **uniquement les changements réellement appliqués**.
- Attention : certains clients envoient un MODE sur leur propre pseudo à la connexion ; ne plante pas, ignore ou réponds simplement (à coordonner avec B).

## 2. Calendrier

| Jours | Tâche | Livrable |
|---|---|---|
| J1-2 | Accords communs, lecture des numériques de B | Interfaces figées |
| J3-4 | Classe Channel + tests seuls ; **diffusion livrée à B** | Classe testée |
| J5-7 | JOIN avec toutes ses vérifications | Rejoindre fonctionne |
| J8-10 | PART, NAMES, nettoyage à la déconnexion | Quitter proprement |
| J11-14 | Tests avec B : messages de channel, plusieurs clients | **Jalon : deux clients discutent** |
| J15-18 | TOPIC, KICK, INVITE | Commandes opérateur de base |
| J19-21 | MODE complet (i, t, k, o, l) | Toutes les commandes du sujet |
| J22-24 | Tests croisés, cas limites | Bugs corrigés |
| J25-26 | README : fonctionnalités et choix techniques des channels | Contribution au README |
| J27-28 | Répétition de défense | Tu expliques chaque mode |

## 3. Scénario de test complet (3 à 4 clients)
1. A rejoint un channel : A est opérateur. B le rejoint : A voit l'arrivée.
2. B écrit dans le channel : A reçoit, B non.
3. A active la clé : un client sans clé est refusé (475), avec la bonne clé il entre.
4. A active l'invitation seule : un client non invité est refusé (473), après INVITE il entre.
5. A fixe une limite à 3 : le quatrième est refusé (471).
6. B change le sujet librement ; A active le mode sujet réservé ; B reçoit alors 482.
7. A donne le statut d'opérateur à B ; B expulse un client : tout le monde voit l'expulsion.
8. Un client se déconnecte brutalement : les autres voient son départ, aucun crash.
9. Le dernier membre part : le channel disparaît ; le rejoindre recrée un channel avec un nouveau créateur opérateur.

## 4. Checklist de fin
- [ ] Toutes les erreurs ont le bon numérique (401, 403, 441, 442, 443, 461, 471, 472, 473, 475, 482)
- [ ] Les messages d'un channel ne reviennent pas à l'émetteur
- [ ] Aucune utilisation d'un client après sa suppression (nettoyage, KICK, invités)
- [ ] Channels vides supprimés, valgrind sans fuite
- [ ] MODE gère plusieurs modes avec paramètres dans le bon ordre
- [ ] Je peux expliquer l'analyse de MODE et chaque mode de tête
