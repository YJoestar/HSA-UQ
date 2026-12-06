# ÉTAPE 5 — TESTS ET VALIDATION

## 1. Tests des fonctionnalités

Les tests utilisent GoogleTest pour les unités et CTest pour l'intégration. Les suites couvrent l'extrapolation, rainflow, courbes S-N, dommage, épaisseur, historiques, robustesse, configuration, sérialisation, infrastructure et rapports.

## 2. Cas normaux, erreurs et limites

Les tests vérifient notamment :

- les poids linéaires et quadratiques ;
- les exemples analytiques de rainflow ;
- les plateaux, valeurs négatives et grandes plages ;
- les points S-N au seuil, à la rupture de pente et sous la limite ;
- les configurations absentes ou contradictoires ;
- les données contenant NaN ou infinies ;
- les temps dupliqués/non croissants ;
- les distances non positives/non croissantes ;
- les rapports hors ligne ;
- les chemins Gmsh/CalculiX disponibles ou absents.

Les cas limites sont complétés par les campagnes combinatoires, de fautes, de performance et de durée longue présentes dans `qa/`.

## 3. Vérification des résultats

Les tests AV1-AV4 comparent les poids rationnels et les champs linéaire/quadratique à des références analytiques. Les tests rainflow reproduisent l'exemple documenté du mémoire. Les tests S-N vérifient les continuités aux seuils. Le dommage compare les identités simples et le cas critique à l'unité.

Les tolérances sont explicites dans les tests. Les écarts sont vérifiés par comparaison numérique, pas uniquement par absence de crash.

## 4. Vérification logicielle et validation physique

- **Vérification logicielle :** confirme que les algorithmes exécutent les équations documentées.
- **Validation physique :** exigerait une comparaison avec des mesures ou des références indépendantes.

Le projet ne revendique aucune validation expérimentale. Les données synthétiques, les résultats FEA locaux et les études de sensibilité sont identifiés selon leur nature.

## 5. Anomalies

Les anomalies significatives sont consignées dans `docs/engineering/DEFECT_LOG.md`. Chaque entrée contient symptôme, cause, composant, correction et test de régression.
