# Guide Personne A : Réseau / Serveur

**Ton rôle** : le moteur du projet. Si ta boucle d'événements est solide, B et C peuvent brancher leurs commandes dessus. Tu es sur le **chemin critique** : un serveur qui accepte plusieurs clients et relaie des lignes doit exister **avant le jour 5**.

**Tes parties** : programme principal, classe Server, Makefile.
**Tu ne touches pas** : l'analyse des commandes et l'authentification (B), la logique des channels (C).

---

## 0. Accords à prendre avec B et C (jour 1)

À décider ensemble et à ne plus changer :
- Ce que contient un client : descripteur, pseudo, nom d'utilisateur, nom réel, hôte, état « mot de passe validé », état « enregistré », tampon d'entrée, tampon de sortie, marque « à supprimer ».
- Ce que le serveur offre aux autres : envoyer une ligne à un client, retrouver un client par pseudo, retrouver / créer / supprimer un channel, donner le mot de passe, donner le nom du serveur, déconnecter un client.
- Ce que B te fournit : une fonction qui reçoit une ligne complète d'un client et la traite.
- Ce que C te fournit : une fonction de nettoyage appelée à chaque déconnexion pour retirer le client de tous ses channels.

## 1. Règles qui donnent 0 (à relire avant chaque commit)

1. Un seul appel d'attente d'événements (poll ou équivalent) pour tout : écoute, lecture, écriture.
2. Aucune lecture, écriture ou acceptation de connexion en dehors d'un retour de cet appel.
3. Ne jamais consulter errno après une lecture ou une écriture pour décider quoi faire.
4. Le seul usage autorisé de fcntl : passer le descripteur en non bloquant.
5. Pas de fork. Aucun crash, même sur coupure brutale ou mémoire pleine.
6. C++98 strict, avec les flags demandés.

## 2. Étapes

### Étape 1 : Makefile (30 min)
- Nom du binaire, compilateur c++, flags de compilation exigés.
- Règles obligatoires : le nom du programme, all, clean, fclean, re.
- Dossier d'objets séparé et dépendances vers les headers pour **éviter tout relink inutile**.
- Vérifier : lancer make deux fois de suite, la seconde ne doit rien faire.

### Étape 2 : arguments et signaux (30 min)
- Exiger exactement deux arguments : port et mot de passe.
- Port numérique dans une plage valide, mot de passe non vide ; sinon message d'erreur clair et sortie propre.
- Gérer l'interruption clavier et l'arrêt : ils doivent seulement lever un drapeau d'arrêt lu par la boucle principale.
- Ignorer le signal d'écriture sur socket fermée pour qu'il ne tue pas le programme.

### Étape 3 : socket d'écoute (1 h)
1. Créer la socket TCP.
2. Activer la réutilisation d'adresse (pour relancer le serveur sans attendre).
3. La passer en non bloquant.
4. La lier au port, puis la mettre en écoute.
5. Vérifier le résultat de **chaque** appel ; en cas d'échec, tout fermer proprement et quitter avec un message.

### Étape 4 : la boucle principale (3 à 4 h) : le cœur du projet
Garder une liste de descripteurs surveillés dont le premier est la socket d'écoute. À chaque tour :
1. Reconstruire ce qu'on surveille : la lecture pour tous les clients, l'écriture **uniquement** pour ceux qui ont des données en attente.
2. Attendre les événements. Si l'attente est interrompue (signal), simplement revérifier le drapeau d'arrêt et recommencer.
3. Si la socket d'écoute est prête : accepter le nouveau client, le passer en non bloquant, lui créer son objet, l'ajouter à la liste.
4. Pour chaque client prêt (parcourir de la fin vers le début) :
   - erreur ou raccrochage : le marquer à supprimer ;
   - prêt en lecture : lire ;
   - prêt en écriture : envoyer.
5. En fin de tour : supprimer les clients marqués (voir étape 5).

**Lecture d'un client**
- Si la lecture indique que le client a fermé : le déconnecter.
- Si la lecture échoue : ne rien faire de plus, on réessaiera au prochain tour (ne pas regarder errno).
- Sinon : ajouter les octets reçus au tampon d'entrée du client.
- Tant que le tampon contient une fin de ligne : extraire la ligne, retirer le retour chariot éventuel, ignorer les lignes vides, la transmettre à la fonction de B.
- Protection : si le tampon dépasse une taille raisonnable sans fin de ligne, déconnecter le client (anti-flood mémoire).
- C'est ce mécanisme qui réussit le **test du sujet** (commande envoyée en trois morceaux avec Ctrl+D).

**Écriture vers un client**
- Envoyer ce qui est dans le tampon de sortie ; retirer du tampon uniquement ce qui est réellement parti. Si l'envoi échoue, garder les données et réessayer au prochain tour.

**Envoyer une ligne à un client** : ajouter la ligne suivie de la fin de ligne dans son tampon de sortie. L'envoi réel se fera au prochain tour où il est prêt en écriture.

### Étape 5 : déconnexion propre (1 h) : le piège principal
Une commande peut provoquer une déconnexion pendant que tu parcours la liste. Supprimer sur le moment fait planter le programme.
- La déconnexion ne fait que **marquer** le client.
- En fin de tour, pour chaque client marqué : appeler le nettoyage de C (prévient les autres membres, retire des channels, supprime les channels vides), fermer le descripteur, le retirer de la liste et de l'annuaire, libérer sa mémoire.
- Si possible, tenter d'envoyer ses dernières données avant de fermer.

### Étape 6 : arrêt propre (30 min)
Quand le drapeau d'arrêt est levé : fermer tous les descripteurs, libérer tous les clients et channels. Vérifier avec valgrind : zéro fuite, zéro descripteur resté ouvert.

### Étape 7 : robustesse (semaine 3)
- Client qui coupe en plein milieu d'un envoi.
- Une centaine de clients connectés en même temps.
- Lignes très longues, lignes sans fin de ligne, caractères inhabituels.
- Échec d'allocation mémoire : capturer l'erreur, déconnecter le client concerné, continuer.
- Aucune fuite de descripteurs après de nombreuses connexions / déconnexions.

## 3. Calendrier

| Jours | Tâche | Livrable |
|---|---|---|
| J1-2 | Accords communs avec B et C, dépôt Git | Interfaces figées |
| J3 | Makefile, arguments, socket d'écoute | Le serveur écoute |
| J4-5 | Boucle principale, tampons, déconnexion différée | **Jalon : plusieurs clients nc, les lignes sont reçues** |
| J6-7 | Branchement de la fonction de B | Les lignes arrivent chez B |
| J8-14 | Aide à l'intégration, correction des bugs réseau, relecture du code de B et C | Deux clients discutent en channel |
| J15-21 | Robustesse, signaux, valgrind, tests de charge | Plus aucun crash |
| J22-24 | Tests croisés sur tout le projet | Bugs corrigés |
| J25-26 | README : sections Instructions et partie technique réseau | Contribution au README |
| J27-28 | Répétition de défense | Tu expliques la boucle ET le code de B et C |

## 4. Scénarios de test
- Se connecter avec nc, envoyer une commande en plusieurs morceaux (test du sujet).
- Ouvrir de nombreux clients en parallèle puis les fermer brutalement.
- Interrompre le serveur au clavier : sortie propre, valgrind propre.
- Envoyer une très longue ligne sans fin de ligne : le serveur reste stable.
- Relancer immédiatement le serveur sur le même port : pas d'erreur d'adresse déjà utilisée.

## 5. Checklist de fin
- [ ] Un seul appel d'attente d'événements dans tout le code
- [ ] Aucune consultation d'errno après lecture / écriture
- [ ] fcntl utilisé uniquement pour le mode non bloquant
- [ ] Test du sujet (commande en trois morceaux) réussi
- [ ] Arrêt propre, valgrind sans fuite
- [ ] Make deux fois de suite : rien ne se recompile
- [ ] Je peux expliquer toute la classe Server à voix haute
