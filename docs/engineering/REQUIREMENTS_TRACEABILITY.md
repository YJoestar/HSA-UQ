# Matrice de traçabilité des exigences

| Exigence enseignant | ID | Documentation | Implémentation | Tests | Statut |
|---|---|---|---|---|---|
| Contexte et problème | R-1.1 | Étape 1 | Évaluation EF | Tests scientifiques | IMPLEMENTED_AND_VERIFIED |
| Utilisateurs | R-1.2 | Étape 1 | GUI/CLI | Revue documentaire | DOCUMENTED_ONLY |
| Objectifs | R-1.3 | Étape 1 | Services | Exécution CTest | IMPLEMENTED_AND_VERIFIED |
| Fonctionnalités | R-1.4 | Étape 1 | `src/domain`, `src/application` | Suite unitaire | IMPLEMENTED_AND_VERIFIED |
| Contraintes | R-1.5 | Étape 1 | CMake/validation | Build | DOCUMENTED_ONLY |
| Acteurs | R-2.1 | Étape 2 | GUI/CLI/FEA | Revue du flux | IMPLEMENTED_NOT_FULLY_VERIFIED |
| Fonctionnalités fonctionnelles | R-2.2 | Étape 2 | Modules existants | CTest | IMPLEMENTED_AND_VERIFIED |
| Interactions | R-2.3 | Étape 2 | CLI/GUI/services | Démonstration | IMPLEMENTED_NOT_FULLY_VERIFIED |
| Classes | R-3.1 | Étape 3 | Headers/C++ | Inventaire | IMPLEMENTED_AND_VERIFIED |
| Attributs/méthodes | R-3.2 | Étape 3 | Headers | Compilation | IMPLEMENTED_AND_VERIFIED |
| Relations | R-3.3 | Étape 3 | Architecture | Revue | IMPLEMENTED_AND_VERIFIED |
| Héritage | R-3.4 | Étape 3/4 | Hiérarchie extrapolation | Test des dérivées | IMPLEMENTED_AND_VERIFIED |
| UML | R-3.5 | Étape 3 | Diagrammes existants | Inspection visuelle | IMPLEMENTED_AND_VERIFIED |
| Création classes/objets | R-4.1 | Étape 4 | Services/fabrique | GoogleTest | IMPLEMENTED_AND_VERIFIED |
| Encapsulation | R-4.2 | Étape 4 | Classes de domaine | Tests | IMPLEMENTED_AND_VERIFIED |
| Constructeurs/destructeurs | R-4.3 | Étape 4 | C++/Qt | Build/tests | IMPLEMENTED_AND_VERIFIED |
| Héritage/polymorphisme | R-4.4 | Étape 4 | `ExtrapolationStrategy` | Tests linéaire/quadratique | IMPLEMENTED_AND_VERIFIED |
| Surcharge | R-4.5 | Étape 4 | Surcharges `AssessmentService::run` | Test en mémoire | IMPLEMENTED_AND_VERIFIED |
| Menu interactif | R-4.6 | Étape 2/4 | `hsa-uq-cli --interactive` | Test EOF/sélection | IMPLEMENTED_NOT_FULLY_VERIFIED |
| Tests fonctionnalités | R-5.1 | Étape 5 | GoogleTest/CTest | Exécution réelle | IMPLEMENTED_AND_VERIFIED |
| Cas normaux/erreurs | R-5.2 | Étape 5 | Validation | Tests d'erreur | IMPLEMENTED_AND_VERIFIED |
| Vérification | R-5.3 | Étape 5 | AV1-AV10 | Résultats CTest/CLI | IMPLEMENTED_AND_VERIFIED |
| Correction anomalies | R-5.4 | Étape 5 | Correctifs/audit | Registre | PARTIAL |
| Présentation générale | R-6.1 | Étape 6 | README/dossier | Revue | IMPLEMENTED_AND_VERIFIED |
| Classes/relations | R-6.2 | Étape 6 | UML/dossier | Revue | IMPLEMENTED_AND_VERIFIED |
| Démonstration | R-6.3 | Guide | CLI/GUI | Démo reproductible | IMPLEMENTED_NOT_FULLY_VERIFIED |
