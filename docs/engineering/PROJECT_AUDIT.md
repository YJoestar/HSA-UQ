# Audit de projet

## Architecture constatée

Le dépôt contient une bibliothèque C++20 indépendante de Qt, une CLI, une application Qt 6, des modules de traitement EF, un générateur de rapport et des suites GoogleTest/CTest. Les modifications locales présentes lors de l'audit ont été préservées et placées sur une branche dédiée.

## Fonctionnalité

Les chemins principaux `validate`, `run`, `verify`, GUI et rapport sont implémentés. Le flux EF existe et a été exercé sur des cas locaux, mais la matrice complète reste incomplète. Le maillage 3D est affiché en filaire sans champ de contrainte.

## Conception C++

La hiérarchie `ExtrapolationStrategy` / `LinearExtrapolation` / `QuadraticExtrapolation` fournit une vraie polymorphisme. `std::unique_ptr`, `const`, `span`, `Result<T, Error>` et des destructeurs virtuels sont employés. Un problème d'audit reconnu est que certains avertissements FEA sont générés par le compilateur et doivent être vérifiés par une analyse plus large.

## Anomalies confirmées

| ID | Description | Gravité | Preuve | Correctif | Statut |
|---|---|---|---|---|---|
| AUD-001 | Aucun menu terminal interactif explicite | High | `src/cli/main.cpp` ne contenait pas `--interactive` | Ajout du menu avec validation EOF/sélection | Corrigé |
| AUD-002 | Le service d'évaluation n'exposait que la forme avec provenance complète | Medium | `include/hsa/assessment.hpp` | Ajout d'une surcharge utile à deux arguments | Corrigé |
| AUD-003 | Documentation académique absente | High | Aucun dossier `docs/projet` | Création des six étapes | Corrigé |
| AUD-004 | Le lancement Windows de Gmsh pouvait lever une exception de chaîne | High | `runProcess()` | Utilisation de `CreateProcessW` UTF-16 | Corrigé et testé |

## Points à poursuivre

Le maillage EF complet, les essais solveurs indépendants, les visualisations de contraintes et toute validation expérimentale restent hors preuve actuelle. Ils sont suivis dans les limitations plutôt que présentés comme terminés.
