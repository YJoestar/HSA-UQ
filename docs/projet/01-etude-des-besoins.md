# ÉTAPE 1 — ÉTUDE DES BESOINS

## 1. Présentation du contexte et du problème

Les assemblages soudés peuvent présenter des concentrations locales de contrainte au pied du cordon. L'évaluation conventionnelle de fatigue repose sur une contrainte structurale de point chaud, obtenue à partir de contraintes calculées à plusieurs distances de la zone soudée, puis extrapolée selon une méthode IIW linéaire ou quadratique. Cette valeur alimente ensuite le comptage des cycles, les courbes S-N, la correction d'épaisseur et l'accumulation de dommage de Palmgren-Miner.

HSA-UQ traite les données d'un historique de contraintes issues d'une modélisation EF ou d'une base CSV. Le logiciel ne remplace pas un solveur EF généraliste. Gmsh et CalculiX constituent des outils externes séparés.

Le problème logiciel est la reproductibilité du chemin complet : lecture des données, validation, extrapolation, rainflow, fatigue, dommage, sensibilité aux distances de référence, audit et rapport. Une incertitude probabiliste physique n'est pas prétendue : les études de robustesse sont des analyses déterministes des paramètres méthodologiques.

## 2. Identification des utilisateurs concernés

| Utilisateur | Rôle | Objectifs | Interactions |
|---|---|---|---|
| Ingénieur en calcul de structures | Prépare les données EF et choisit les configurations | Obtenir une contrainte de point chaud traçable | GUI, CSV/JSON, rapport |
| Ingénieur en fatigue | Configure courbe S-N, épaisseur et dommage | Vérifier les cycles et le dommage Miner | GUI, CLI, rapports |
| Chercheur ou étudiant | Étudie les effets des méthodes IIW et des distances | Reproduire les vérifications et sensibilités | CLI, tests, documentation |
| Mainteneur logiciel | Développe et vérifie les composants | Construire, tester et corriger le projet | CMake, C++, tests |

Les systèmes externes Gmsh, CalculiX et le système de fichiers sont des acteurs techniques, pas des utilisateurs internes.

## 3. Définition des objectifs de l'application

| Objectif | Fonctionnalité correspondante | Critère vérifiable |
|---|---|---|
| Automatiser le traitement des contraintes | Chargement CSV et historique temporel | Données valides transformées en série de point chaud |
| Appliquer les méthodes IIW | Extrapolation linéaire/quadratique | Poids exacts reproduits dans les tests AV1-AV4 |
| Comptabiliser les cycles | Convention `thesis_four_point` | Exemple de l'annexe du mémoire reproduit |
| Évaluer la fatigue | Courbes S-N, correction d'épaisseur, Miner | Résultats unitaires et intégration vérifiés |
| Quantifier une sensibilité déterministe | Robustesse des distances de référence | Résultats bornés et sérialisés |
| Garantir la traçabilité | SHA-256, audit, JSON et rapport HTML | Journaux déterministe/volatile présents |
| Offrir deux interfaces | GUI Qt 6 et CLI | Exécution testée via CMake/CTest |

## 4. Fonctionnalités nécessaires

| ID | Fonctionnalité | Description | Priorité | État | Preuve |
|---|---|---|---|---|---|
| F-001 | Chargement des entrées | Charger JSON, CSV et métadonnées | Critique | Implémenté | `src/infrastructure/` |
| F-002 | Validation | Rejeter données manquantes, non finies et incohérentes | Critique | Implémenté | tests d'infrastructure |
| F-003 | Extrapolation | Calculer linéairement ou quadratiquement | Critique | Implémenté | `src/domain/extrapolation.cpp` |
| F-004 | Rainflow | Compter les cycles selon la convention déclarée | Critique | Implémenté | `src/domain/rainflow.cpp` |
| F-005 | Courbe S-N | Appliquer les branches CA/VA et les limites | Critique | Implémenté | `src/domain/sn_curve.cpp` |
| F-006 | Dommage Miner | Accumuler les contributions par bin | Critique | Implémenté | `src/domain/damage.cpp` |
| F-007 | Sensibilité | Étudier les distances de référence | Haute | Implémenté | `src/domain/robustness.cpp` |
| F-008 | Rapport | Générer HTML hors ligne avec données actuelles | Haute | Implémenté | `src/reporting/report.cpp` |
| F-009 | Interface Qt | Navigation, configuration et résultats | Haute | Implémenté | `src/gui/` |
| F-010 | Interface CLI | `run`, `validate`, `verify`, `info`, `fea`, menu interactif | Haute | Implémenté | `src/cli/main.cpp` |
| F-011 | Intégration EF | Découvrir et lancer Gmsh/CalculiX | Moyenne | Partielle | limitations EF documentées |

## 5. Contraintes du système

### Contraintes techniques

- C++20, CMake 3.21+, Qt 6.2+ pour la GUI.
- Microsoft Windows est la plateforme actuellement vérifiée.
- Gmsh et CalculiX sont des dépendances externes facultatives.
- Les entrées utilisent JSON et CSV ; les sorties utilisent JSON, HTML et journaux d'audit.

### Contraintes scientifiques

- Les unités sont cohérentes entre MPa, mm, secondes et cycles.
- Les valeurs non finies, les temps dupliqués et les distances non croissantes sont rejetés.
- Les formules ne sont pas modifiées au profit des tests.
- L'évaluation physique expérimentale n'est pas revendiquée.

### Contraintes fonctionnelles et fiabilité

- Les erreurs doivent identifier le code, le message et le contexte.
- Les fichiers absents, les formats invalides et les processus externes en échec doivent produire une sortie contrôlée.
- Les actions visibles de l'application doivent avoir un comportement réel ou être indisponibles explicitement.

### Contraintes environnementales

- Mémoire et performance dépendent de la taille du jeu de données ; aucune cible absolue n'est déclarée sans mesure.
- La visualisation 3D utilise les ressources OpenGL du système.
- Les chemins Windows et les exécutables externes doivent être découverts explicitement.

## 6. Exigences de qualité mesurables

- Fiabilité : les rejets d'entrée doivent être testés avec des cas normaux et d'erreur.
- Maintenabilité : le noyau reste indépendant de Qt.
- Reproductibilité : mêmes entrées, configuration et version doivent produire les mêmes données déterministes.
- Numericité : les vérifications AV1-AV10 utilisent des tolérances définies dans le code.
- Testabilité : les classes, services et intégrations sont accessibles à GoogleTest et CTest.
