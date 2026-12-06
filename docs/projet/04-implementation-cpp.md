# ÉTAPE 4 — IMPLÉMENTATION EN C++

## 1. Classes et objets

Le noyau est une bibliothèque statique `hsa_core` indépendante de Qt. Le CLI construit `AssessmentService`, puis appelle `executeAssessmentFile()` avec le fichier JSON. La GUI construit les mêmes objets dans `src/gui/project_model.cpp`. Les classes de domaine sont instanciées par la fabrique `makeExtrapolationStrategy()`.

## 2. Encapsulation

`StressDataset` conserve ses vecteurs en membres privés. `AssessmentConfiguration` regroupe les paramètres validés par les fonctions du domaine. Les résultats sont retournés comme des structures déclaratives dont les états sont produits par les services.

## 3. Constructeurs, destructeurs et RAII

- Les stratégies utilisent des constructeurs par défaut et un destructeur virtuel par défaut.
- `QProcess` utilise la propriété parent/enfant et la gestion automatique des objets Qt.
- Les pointeurs internes du noyau utilisent `std::unique_ptr`.
- Les flux fichiers sont ouverts localement avec vérification des erreurs.

## 4. Héritage et polymorphisme

Exemple réel issu de `include/hsa/extrapolation.hpp` :

```cpp
class ExtrapolationStrategy {
public:
    virtual ~ExtrapolationStrategy() = default;
    virtual Result<ExtrapolationWeights> computeWeights(
        const std::vector<double>& ratios) const = 0;
};
```

`LinearExtrapolation` et `QuadraticExtrapolation` dérivent de cette base et utilisent `override`. `AssessmentService` reçoit la stratégie via `std::unique_ptr` et la passe par référence aux fonctions de domaine.

## 5. Surcharge de méthodes

`AssessmentService::run` propose une surcharge à deux arguments pour les données déjà en mémoire :

- `run(configuration, dataset)`.
- `run(configuration, dataset, datasetPath, configurationPath, configSha256, datasetSha256)`.

La surcharge courte délègue à la forme traçable complète avec des valeurs de provenance vides. Elle évite de dupliquer l'algorithme et sert aux appels directes/tests en mémoire.

## 6. Menu interactif

Le binaire CLI accepte `--interactive`. Le menu utilise `executeAssessmentFile()`, `BenchmarkRunner`, `FEAExecutionService` et les fonctions de rapport existantes. Il ne contient aucun calcul scientifique dupliqué.

## 7. Qualité C++

Le noyau utilise `const`, `std::unique_ptr`, `std::span`, `std::optional`, `Result<T, Error>` et des classes finales lorsque l'héritage n'est pas prévu. Les compilations active les avertissements GCC/MSVC. Une analyse détaillée reste disponible dans `docs/engineering/PROJECT_AUDIT.md`.
