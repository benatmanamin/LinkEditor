#!/bin/bash

# Vérifier qu'un fichier a été passé en argument
if [ $# -eq 0 ]; then
  echo "Usage: $0 <fichier_ELF>"
  exit 1
fi

# Fichier ELF à tester
FILE=$1

# Vérifier si le fichier existe
if [ ! -f "$FILE" ]; then
  echo "Le fichier $FILE n'existe pas."
  exit 1
fi

# Fonction de nettoyage pour normaliser la sortie
# 1. grep "0x" : Ne garde que les lignes contenant des données hexadécimales (ignore les titres et les NOTES)
# 2. tr -s ' ' : Remplace les espaces multiples par un seul espace
# 3. sed 's/^[ \t]*//' : Supprime les espaces au tout début de la ligne
clean_output() {
    grep "0x" | tr -s ' ' | sed 's/^[ \t]*//'
}

# Obtenir le nombre de sections du fichier ELF
nb_sections=$(readelf -h "$FILE" | grep "Number of section headers:" | awk '{print $5}')

echo "Comparaison des sections par index..."

# Comparer les sections par numéro
for i in $(seq 0 $((nb_sections - 1))); do
    # On applique le filtre clean_output aux deux commandes
    program=$(./Read -x $i "$FILE" | clean_output)
    readelf=$(arm-none-eabi-readelf -x $i "$FILE" | clean_output)
    
    if [ "$program" != "$readelf" ]; then
        echo -e "\e[31mDifférence trouvée pour la section index $i\e[0m"
        echo "---------------- PROGRAM ----------------"
        echo "$program"
        echo "---------------- READELF ----------------"
        echo "$readelf"
        exit 1
    fi
done

echo "Comparaison des sections par nom..."

# Extraire et comparer les sections par nom
arm-none-eabi-readelf -WS "$FILE" | grep -o '\.[a-zA-Z0-9_.-]*' | sort | uniq | while read -r section_name; do
    # On ignore la section .shstrtab et .symtab si ton programme ne les gère pas parfaitement comme readelf
    # Sinon, on applique le même filtre
    program=$(./Read -x "$section_name" "$FILE" | clean_output)
    readelf=$(arm-none-eabi-readelf -x "$section_name" "$FILE" | clean_output)

    if [ "$program" != "$readelf" ]; then
        echo -e "\e[31mDifférence trouvée pour la section $section_name\e[0m"
        echo "---------------- PROGRAM ----------------"
        echo "$program"
        echo "---------------- READELF ----------------"
        echo "$readelf"
        exit 1
    fi
done

# Afficher en vert 
echo -e "\e[32mAucune différence trouvée.\e[0m"

exit 0
