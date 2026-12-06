# ÉTAPE 6 — DOCUMENTATION ET PRÉSENTATION

## 1. Présentation générale

HSA-UQ est une application C++20 Qt 6 et CLI pour le traitement des contraintes de point chaud et l'évaluation de fatigue des structures soudées. Les principaux modules sont les domaines numériques, les services d'application, les infrastructures de lecture/audit, les rapports et les interfaces.

L'application partage un noyau `hsa_core` entre la GUI et le CLI. Gmsh et CalculiX restent des outils externes.

## 2. Présentation des classes et relations

La conception orientée objet est décrite dans [03-conception-orientee-objet.md](03-conception-orientee-objet.md). Les principales relations sont :

- héritage : stratégies linéaire/quadratique dérivant de `ExtrapolationStrategy`;
- composition : configuration, données, colonnes et résultats;
- dépendance : `AssessmentService` vers les composants numériques;
- relations Qt : propriété des widgets par la hiérarchie QObject.

Les diagrammes source et SVG existent dans `docs/architecture/`.

## 3. Démonstration de l'application

La procédure reproductible est dans [guide-demonstration.md](guide-demonstration.md). Elle couvre :

- lancement du CLI ;
- validation et exécution d'une configuration synthétique ;
- lecture des résultats ;
- ouverture du rapport HTML ;
- lancement du menu interactif ;
- lancement optionnel de la GUI ;
- vérification des outils EF disponibles.
