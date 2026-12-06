# Guide de démonstration

## Prérequis

- Build Windows Release créé avec CMake.
- Qt 6 disponible pour la GUI.
- Un jeu d'exemple valide, par exemple `examples/demo/assessment.json`.

## CLI

```powershell
cmake --preset windows-release
cmake --build build/release --parallel
build/release/bin/hsa-uq-cli.exe validate examples/demo/assessment.json
build/release/bin/hsa-uq-cli.exe run examples/demo/assessment.json --out reports/demo
build/release/bin/hsa-uq-cli.exe verify
build/release/bin/hsa-uq-cli.exe --interactive
```

L'exécution doit afficher l'identifiant d'évaluation, le nombre d'échantillons, la méthode principale, les plages de contrainte, les cycles, le dommage Miner et les chemins de sortie. Les données fournies sont synthétiques ; elles ne constituent pas une validation expérimentale.

## Menu interactif

Depuis `--interactive`, choisir :

1. valider une configuration ;
2. exécuter une évaluation ;
3. afficher les informations ;
4. lancer les vérifications AV1-AV10 ;
5. vérifier Gmsh/CalculiX ;
6. quitter.

Saisir une valeur hors plage doit afficher un message de correction. Une fin d'entrée (`EOF`) doit fermer le menu proprement.

## Rapport hors ligne

Ouvrir le fichier `report.html` créé dans `reports/demo` dans un navigateur. Le Plotly fourni est local. La page doit afficher les données du calcul courant, les métadonnées et les limitations.

## GUI

```powershell
build/release/bin/hsa-uq-desktop.exe
```

Le professeur peut ouvrir la page Vue d'ensemble, importer ou charger le projet démonstrateur, lancer l'évaluation, consulter les résultats et ouvrir le rapport. Les écrans ne doivent pas présenter les données synthétiques comme des données de mesure.

## Erreurs

Tester un chemin JSON absent et un fichier CSV contenant une valeur non finie. La commande doit retourner une erreur sans poursuivre silencieusement.
