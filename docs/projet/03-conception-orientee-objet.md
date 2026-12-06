# ÉTAPE 3 — CONCEPTION ORIENTÉE OBJET

## 1. Identification des classes

| Classe/structure | Module | Responsabilité | Source |
|---|---|---|---|
| `ExtrapolationStrategy` | Domaine | Interface polymorphique d'extrapolation | `include/hsa/extrapolation.hpp` |
| `LinearExtrapolation` | Domaine | Extrapolation IIW à deux points | `src/domain/extrapolation.cpp` |
| `QuadraticExtrapolation` | Domaine | Extrapolation IIW à trois points | `src/domain/extrapolation.cpp` |
| `StressDataset` | Domaine | Série temporelle et colonnes aux ratios | `include/hsa/stress_history.hpp` |
| `RainflowCounter` | Domaine | Comptage des cycles | `include/hsa/rainflow.hpp` |
| `SNCurve` | Domaine | Évaluation des courbes S-N | `include/hsa/sn_curve.hpp` |
| `MinerDamageCalculator` | Domaine | Accumulation du dommage | `include/hsa/damage.hpp` |
| `AssessmentService` | Application | Orchestre une évaluation | `src/application/assessment_service.cpp` |
| `ConfigurationRepository` | Infrastructure | Charge et localise une configuration | `src/application/repositories.cpp` |
| `DatasetRepository` | Infrastructure | Charge et hache un CSV | `src/application/repositories.cpp` |
| `FEAExecutionService` | Infrastructure | Lance et analyse Gmsh/CalculiX | `src/infrastructure/fea_execution_service.cpp` |
| `ReportGenerator` | Présentation | Génère les sorties HTML/JSON/audit | `src/reporting/report.cpp` |

## 2. Attributs, méthodes et invariants

`ExtrapolationStrategy` expose les méthodes virtuelles `id()`, `displayName()`, `nominalRatios()`, `requiredPointCount()` et `computeWeights()`. Le destructeur virtuel assure la destruction correcte des implémentations. `extrapolate()` est implémenté une fois dans la classe de base et délègue les poids aux dérivées.

`LinearExtrapolation` exige exactement deux distances strictement positives et croissantes. `QuadraticExtrapolation` exige trois distances. Les poids calculés doivent avoir une somme égale à un.

`AssessmentService` reçoit la configuration et le jeu de données par valeur ou référence. Il valide la configuration, construit la courbe, le correcteur d'épaisseur, les stratégies et les études de robustesse. Il ne crée pas de widgets Qt.

`StressDataset` encapsule les vecteurs temporels et les colonnes dans des données privées. Les méthodes d'accès permettent de vérifier les tailles et de produire des séries aux distances demandées.

## 3. Relations

- `LinearExtrapolation` et `QuadraticExtrapolation` réalisent une relation d'héritage avec `ExtrapolationStrategy`.
- `AssessmentService` dépend des stratégies, du pipeline, de la courbe S-N, de l'épaisseur et de la robustesse.
- `runPipeline()` utilise une référence vers `ExtrapolationStrategy`, ce qui permet le dispatch dynamique.
- `StressDataset` agrège des colonnes et des échantillons par composition de données.
- `FEAPage` possède ou supervise des objets Qt dans des relations parent/enfant cohérentes avec QObject.

## 4. Héritage et polymorphisme

La hiérarchie d'extrapolation est un usage pertinent du polymorphisme : les deux méthodes partagent un contrat mais utilisent des poids différents. `makeExtrapolationStrategy()` retourne `std::unique_ptr<ExtrapolationStrategy>`. Les appels du service d'évaluation passent par l'interface abstraite sans `dynamic_cast`.

Le destructeur virtuel est présent. Les méthodes dérivées utilisent `override`.

## 5. Diagrammes UML

Des vues réelles sont disponibles dans [docs/assets/architecture/](../assets/architecture/) et les sources éditables dans [docs/architecture/source/](../architecture/source/). Les vues pertinentes incluent les dépendances de compilation, le modèle objet et les flux runtime.
