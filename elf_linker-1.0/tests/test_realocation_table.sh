#!/bin/bash

# Vérifier qu'un fichier a été passé en argument
if [ $# -eq 0 ]; then
  echo "Usage: $0 <fichier_ELF>"
  exit 1
fi

FILE=$1

if [ ! -f "$FILE" ]; then
  echo "Le fichier $FILE n'existe pas."
  exit 1
fi

# Fonction de normalisation
# 1. Remplace "1 entries" par "1 entry" pour ignorer l'erreur grammaticale
# 2. Supprime les espaces multiples et les tabulations
normalize() {
    sed 's/1 entries/1 entry/g' | tr -s ' ' | sed 's/^[ \t]*//'
}

# On sauvegarde les sorties dans des fichiers temporaires pour utiliser 'diff'
OUT_PROG=$(mktemp)
OUT_REF=$(mktemp)

# Exécution et normalisation
./Read -r "$FILE" | normalize > "$OUT_PROG"
arm-none-eabi-readelf -r "$FILE" | normalize > "$OUT_REF"

# Comparaison avec diff
# -w ignore les espaces blancs (juste au cas où)
# -B ignore les lignes vides
if diff -w -B "$OUT_PROG" "$OUT_REF" > /dev/null; then
    echo -e "\e[32mTest réussi pour le fichier: $FILE\e[0m"
    rm "$OUT_PROG" "$OUT_REF"
    exit 0
else
    echo -e "\e[31mErreur : Différences trouvées !\e[0m"
    echo "Voici les différences ( < Ton Programme | > Readelf ) :"
    # Affiche la différence précise
    diff -w -B "$OUT_PROG" "$OUT_REF"
    
    rm "$OUT_PROG" "$OUT_REF"
    exit 1
fi
