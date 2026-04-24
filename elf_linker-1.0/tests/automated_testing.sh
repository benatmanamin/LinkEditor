#!/bin/bash

# Définition des sources : on inclut les deux dossiers ici
sources="./echantillons_elf/*.o ./big_endian/*.o"
chemin_script="./tests"

# Si aucun argument n'est donné, exécuter tous les tests
if [ -z "$1" ]; then
  echo "Aucun argument spécifié, exécution de tous les tests..."
  sequences="1 2 3 4 5 "
else
  sequences="$1"
fi

# Vérifie s'il existe des fichiers .o dans l'un ou l'autre des dossiers
if ! ls $sources 1> /dev/null 2>&1
then
    echo "Aucun fichier .o trouvé dans les répertoires cibles."
    exit 1
fi

# Exécuter les boucles en fonction des séquences définies
for seq in $sequences; do
  case "$seq" in

    1)
      # Boucle 1 - Test header
      echo "--Exécution de la boucle 1 - Test header--"
      # On boucle sur la variable $sources qui contient les deux chemins
      for s_file in $sources; do
        if [ -f "$s_file" ]; then
          echo "    Exécution du test pour le fichier: $(basename $s_file)"
          $chemin_script/test1_header.sh "$s_file"
        fi
      done
      ;;

    2)
      # Boucle 2 - Test de la table d'index de section
      echo "--Exécution de la boucle 2 - Test de la table d'index de section--"
      for elf_file in $sources; do
        if [ -f "$elf_file" ]; then
          echo "    Exécution du test pour le fichier: $(basename $elf_file)"
          $chemin_script/test_tableSection.sh "$elf_file"
        fi
      done
      ;;

    3)
      # Boucle 3 - Test de la table de sections
      echo "--Exécution de la boucle 3 - Test de la table de sections--"
      for elf_file in $sources; do
        if [ -f "$elf_file" ]; then
          echo "    Exécution du test pour le fichier: $(basename $elf_file)"
          $chemin_script/test_print_section.sh "$elf_file"
        fi
      done
      ;;
    4)
      # Boucle 4 - Test de la table de symbole
      echo "--Exécution de la boucle 4 - Affichage de la table de symbole--"
      for elf_file in $sources; do
        if [ -f "$elf_file" ]; then
          echo "    Exécution du test pour le fichier: $(basename $elf_file)"
          $chemin_script/test_affichage_table_symbole.sh "$elf_file"
        fi
      done
    ;;

    5)
      # Boucle 5 - Test de la table de réallocation
      echo "--Exécution de la boucle 5 - Test de la table de réallocation--"
      for elf_file in $sources; do
        if [ -f "$elf_file" ]; then
          echo "    Exécution du test pour le fichier: $(basename $elf_file)"
          $chemin_script/test_realocation_table.sh "$elf_file"
        fi
      done
      ;;
    *)
      echo "Numéro de boucle invalide: $seq. Veuillez spécifier un numéro entre 1 et 5."
      exit 1
      ;;
  esac
done
