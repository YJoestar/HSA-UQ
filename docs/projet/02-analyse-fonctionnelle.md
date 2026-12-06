# ÉTAPE 2 — ANALYSE FONCTIONNELLE

## 1. Identification des acteurs

| Acteur | Responsabilité | Interaction |
|---|---|---|
| Ingénieur/Utilisateur | Charge les données, configure et consulte les résultats | GUI ou CLI |
| Chercheur/Étudiant | Reproduit les calculs et lance les vérifications | CLI et fichiers de données |
| Gmsh | Génère le maillage à partir de la géométrie | Processus externe lancé par le flux EF |
| CalculiX | Résout le modèle EF et produit `.frd` | Processus externe lancé par le flux EF |
| Système de fichiers | Fournit les JSON/CSV/maillages et reçoit les rapports | Entrées/sorties locales |

## 2. Fonctionnalités et cas d'utilisation

| UC | Nom | Acteur | Préconditions | Scénario nominal | Erreurs |
|---|---|---|---|---|---|
| UC-01 | Valider une configuration | Utilisateur | JSON disponible | Charger, résoudre le CSV, valider | Configuration absente ou invalide |
| UC-02 | Exécuter une évaluation | Utilisateur | Configuration et données valides | Extrapoler, compter, évaluer, sérialiser | Données invalides ou échec d'écriture |
| UC-03 | Générer un rapport | Utilisateur | Évaluation réussie | Produire HTML/JSON/audit hors ligne | Plotly ou répertoire indisponible |
| UC-04 | Rechercher les distances | Utilisateur | Robustesse activée | Exécuter les bornes/cas nommés | Intervalle manquant |
| UC-05 | Vérifier les méthodes | Chercheur | Application construite | Exécuter AV1-AV10 | Cas en échec |
| UC-06 | Lancer un flux EF | Ingénieur | Gmsh/CalculiX disponibles | Mailler, résoudre, parser, évaluer | Outil absent ou processus en échec |
| UC-07 | Utiliser le menu interactif | Utilisateur terminal | CLI disponible | Choisir une action réelle | Entrée invalide ou EOF |

## 3. Interactions entre utilisateurs et système

### Scénario principal

1. L'utilisateur lance la GUI ou `hsa-uq-cli run`.
2. Le fichier de configuration est chargé.
3. Le CSV est résolu par rapport au répertoire de configuration.
4. Les paramètres et le jeu de données sont validés.
5. `AssessmentService` crée les stratégies sélectionnées.
6. Le pipeline applique les poids, rainflow, S-N, épaisseur et Miner.
7. Les résultats sont affichés ou sérialisés.

### Scénario de validation

La commande `validate` charge et vérifie uniquement la configuration et le jeu de données. Elle ne doit pas produire de rapport.

### Scénario d'erreur

Une configuration absente, un CSV malformé ou une valeur non finie retourne un `Result<T, Error>` et un message avec code et contexte. La CLI utilise des codes de sortie différents pour les entrées invalides et les erreurs de génération.

### Scénario de rapport

Après un calcul, `ReportGenerator` écrit un HTML hors ligne, les résultats JSON et les journaux déterministe/volatile dans un répertoire local. Aucun script externe n'est téléchargé.

### Scénario EF

Le service EF vérifie les exécutables, lance Gmsh/CalculiX, puis analyse les fichiers produits. Les erreurs sont retournées au lieu d'être masquées. L'interface Qt effectue le suivi asynchrone via `QProcess`.

## 4. Menu interactif

La commande suivante ouvre un menu terminal réel :

```powershell
build/release/bin/hsa-uq-cli.exe --interactive
```

Les options valident ou exécutent une configuration, affichent les informations, lancent AV1-AV10, vérifient Gmsh/CalculiX et quittent. Une sélection invalide ou une fin d'entrée est gérée.

Les interactions principales sont documentées par les diagrammes dans `docs/architecture/source/`.
