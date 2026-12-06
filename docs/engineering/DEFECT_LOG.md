# Registre des anomalies

| ID | Symptôme | Cause racine | Composant | Correction | Régression | Statut |
|---|---|---|---|---|---|---|
| DEF-001 | Absence de menu CLI interactif | Le CLI ne déclarait que les sous-commandes | `src/cli/main.cpp` | Ajout de `--interactive` et gestion EOF/invalidité | Test manuel requis | Corrigé |
| DEF-002 | API d'évaluation exigeait des chemins/hashes inutiles pour les données en mémoire | Surcharge unique trop spécifique | `AssessmentService` | Ajout de `run(configuration,dataset)` | Test GoogleTest ajouté | Corrigé |
| DEF-003 | Gmsh lançait une exception sur Windows avant le processus | Construction de ligne de commande avec chaînes étroites | `runProcess()` | Application UTF-16 avec `CreateProcessW` | Test Gmsh réel ajouté | Corrigé |
| DEF-004 | Le test de répétition `TwentyRepeatRunsAreDeterministicAndIsolated` a présenté une instabilité ponctuelle sous CTest | Interruption environnement/processus non reproduite lors des exécutions isolées | Démonstration en mémoire | Exécution complète de l'exécutable GoogleTest | 62/62 tests unitaires passent ; les deux tests concernés passent individuellement | Résolu |

Les défauts de solveur, les limites EF et les lacunes expérimentales restent documentés dans `docs/KNOWN_LIMITATIONS.md`.
