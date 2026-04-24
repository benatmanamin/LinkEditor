#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>
#include "Utils.h"
#include "affiche_sections.h"
#include "affiche_entete.h"
#include "affiche_table_sections.h"


// Vérifie si une chaîne de caractères représente un entier
int is_integer(const char *str) {
    int x;
    if (!str) return 0; // avoid null pointer
    return sscanf(str, "%d", &x) == 1;
}


// Récupère l'index d'une section par son nom ou son numéro
int getsection(SectionTable s, const char* c, int be){
    if (is_integer(c)) return atoi(c);
    for (int i=0; i<s.nbSec; i++){
        if (!strcmp(c, get_section_name(s, i, be))) return i;
    }
    return -1;
}



// Affiche le contenu brut (hexadécimal et ASCII) d'une section (ou un point si ce n'est pas iprimable)
void print_bytes(SectionTable s, int index, int be){
    unsigned char *section_data = (unsigned char *) s.content[index];
    int size = read32(s.headers[index].sh_size, be);
    char c[16];    
    for (int k=0; k<size; k++){
        // printing offset (from the beggining of the section)
        if (k % 16 == 0){
            if (k>0){
                for (int i = 0; i < 16; i++) {
                    if (c[i])
                        printf("%c", c[i]);
                }
            }    
            printf("\n  0x%08x ", k);
        } 
        // reading and printing byte by byte:
        printf("%02x", section_data[k]);
        if ( section_data[k]>= 0x20 && section_data[k] <= 0x7e)
            c[k%16] = (char)section_data[k];
        else
            c[k%16] = '.';
        
        // space between each 4bytes
        if ((k + 1) % 4 == 0) printf(" ");
        // end of line

    }
    // code ascii de la derniere ligne + les espaces avant:
    int rest = ((int)size)%16;
    if (rest==0) rest=16;
    else for (int i=rest*2; i<35; i++) printf(" ");
    for (int i = 0; i < rest; i++) {
        if (c[i])
            printf("%c", c[i]);
    }
    printf("\n\n");
    free(section_data);
}



// Affiche une section spécifique demandée par l'utilisateur
int print_sections(SectionTable s, const char* nomfichier_ou_nombre, int be){

    int section_index = getsection(s, nomfichier_ou_nombre, be);
    if (section_index ==-1 || section_index>=s.nbSec) {
        perror("section does not exist !\n");
        exit(EXIT_FAILURE);
    }

    char* name = get_section_name(s, section_index, be);
    Elf32_Shdr section = s.headers[section_index];
    // if section has no bytes
    if (section.sh_type == SHT_NOBITS || read32(section.sh_size, be)<=0) {
        printf("Section '%s' has no data to dump.\n", name);
        return 0;
    }
    printf("\nHex dump of section '%s':", name );

    
    
    for (int i = 0; i < s.nbSec; i++) {
            if ((s.headers[i].sh_type == SHT_REL || s.headers[i].sh_type == SHT_RELA) &&
                ((int)s.headers[i].sh_info == section_index))
                    printf("\n NOTE: This section has relocations against it, but these have NOT been applied to this dump.");
    }
    
    print_bytes(s, section_index, be);
    return 1;

}

