#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>

#include "affiche_entete.h"
#include "affiche_table_sections.h"
#include "affiche_sections.h"
#include "afficheTdS.h"
#include "affiche_reloc.h"
#include "Utils.h"
#include "merge_sections.h"


/* Alignement */
uint32_t align(uint32_t value, uint32_t align_val) {
    if (align_val <= 1) return value;
    return (value + align_val - 1) & ~(align_val - 1);
}

/* Ajouter le nom de section à la table shstrtab */
int add_shstr(char *tab, int *size, const char *name) {
    for (int i = 0; i < *size; ) {
        if (strcmp(tab + i, name) == 0) return i;
        i += strlen(tab + i) + 1;
    }
    int pos = *size;
    strcpy(tab + pos, name);
    *size += strlen(name) + 1;
    return pos;
}

/* Fusion des sections */
SectionTable mergeSectionsTables(SectionTable sections1, SectionTable sections2 ,Elf32_Ehdr* header , int be) {


    // ne pas oublier les free
    SectionTable sections;
    sections.headers = malloc(sizeof(Elf32_Shdr) * (sections1.nbSec + sections2.nbSec));
    sections.shstrtab = calloc(1, sections1.size_shstrtab+sections2.size_shstrtab);
    sections.content = malloc(sizeof(char*) * (sections1.nbSec + sections2.nbSec));
    if (!(sections.headers && sections.shstrtab && sections.content)) {
        perror("erreur d'allocation de memoire dans merge_sections!\n");
        exit(EXIT_FAILURE);
    }
    sections.nbSec = 0;
    sections.size_shstrtab = 0;

    // Copie des sections du fichier 1
    for (int i = 0; i < sections1.nbSec; i++) {
        sections.headers[sections.nbSec] = sections1.headers[i];
        if(sections1.headers[i].sh_type == SHT_PROGBITS){ // pourquoi car normalement il y a deja une allocation de memoire
            Elf32_Word size = read32(sections.headers[sections.nbSec].sh_size,be);
            sections.content[sections.nbSec]=malloc(size);
            if (!sections.content[sections.nbSec]){
                perror("echec alloc section content in merge sections section 1\n");
                exit(EXIT_FAILURE);
            }
            memcpy(sections.content[sections.nbSec],sections1.content[i],size);
        }
        sections.headers[sections.nbSec].sh_name = read32(add_shstr(sections.shstrtab, &sections.size_shstrtab,get_section_name(sections1,i,be)),be);
        sections.nbSec++;
    }

    // Fusion des sections du fichier 2
    for (int j = 1; j < sections2.nbSec; j++) {
        const char *name2 = get_section_name(sections2,j,be);
        int found = -1;


        // mettre cette boucle dans le parcour de la première section
        for (int i = 0; i < sections.nbSec; i++) {
            if (sections.headers[i].sh_type == sections2.headers[j].sh_type && strcmp(sections.shstrtab + read32(sections.headers[i].sh_name,be), name2) == 0 ) {
                found = i; break;
            }
        }


        char *tmp = NULL;
        if (found != -1) { 
            // Fusion de la taille 
            Elf32_Word size1 = read32(sections.headers[found].sh_size,be);
            Elf32_Word size2 = read32(sections2.headers[j].sh_size,be);

            if (strcmp(name2, ".ARM.attributes") != 0) sections.headers[found].sh_size += read32(size2,be); 
            if (read32(sections2.headers[j].sh_addralign,be) > read32(sections.headers[found].sh_addralign,be)) sections.headers[found].sh_addralign = sections2.headers[j].sh_addralign;
            if(sections2.headers[j].sh_type == SHT_PROGBITS){  
                if (sections.content[found]) {
                    tmp =realloc(sections.content[found],read32(sections.headers[found].sh_size,be)); 
                }
                else 
                        sections.content[found] = malloc(read32(sections.headers[found].sh_size,be));
                
                if (!tmp && read32(sections.headers[found].sh_size,be)!=0){
                    perror("echec allocation section content in merge sections (whent same name and type is found and is SHT_PROGBITS)\n");
                    exit(EXIT_FAILURE);
                }
                else{
                    sections.content[found] = tmp;
                }
                
                memcpy(sections.content[found]+size1,sections2.content[j],size2);
            }
        } else {
            sections.headers[sections.nbSec] = sections2.headers[j];
            if(sections2.headers[j].sh_type == SHT_PROGBITS){ // pourquoi car normalement il y a deja une allocation de memoire
                Elf32_Word size = read32(sections.headers[sections.nbSec].sh_size,be);
                sections.content[sections.nbSec]=malloc(size);
                if (!sections.content[sections.nbSec]){
                    perror("echec alloc section content in merge sections section 2\n");
                    exit(EXIT_FAILURE);
                }
                memcpy(sections.content[sections.nbSec],sections2.content[j],size);
            }
            sections.headers[sections.nbSec].sh_name = read32(add_shstr(sections.shstrtab, &sections.size_shstrtab, name2),be);
            sections.nbSec++;
        }
    }

    //sh_link
    for (int i = 0; i < sections.nbSec; i++){
        uint32_t idx = read32(get_section_idx(sections,".symtab",be),be);
        if (read32(sections.headers[i].sh_type,be)==SHT_REL)
            sections.headers[i].sh_link=idx;
    }

    // sh_link de symtab est .strtab :
    sections.headers[get_section_idx(sections,".symtab",be)].sh_link=read32(get_section_idx(sections,".strtab",be),be);


    // Ajustement de la taille finale et le contenu de shstrtab et du e_shstrndx du e_header :
    for (int i = 0; i < sections.nbSec; i++) {
        if (strcmp(get_section_name(sections,i,be), ".shstrtab") == 0) {
            sections.headers[i].sh_size = read32(sections.size_shstrtab,be);
            header->e_shstrndx = read16(i,be);
            sections.content[i]=malloc(read32(sections.size_shstrtab,be));
            if (!sections.content[i]){
                perror("echec alloc section content in merge sections shstrtab\n");
                exit(EXIT_FAILURE);
            }
            memcpy(sections.content[i],sections.shstrtab,sections.size_shstrtab);
            break;
        }
    }

    return sections;
}


/* Ajustement des offsets */
void recompute_offsets(SectionTable *st, Elf32_Ehdr *ehdr , RelocationTable relTab,int be) {
    uint32_t off = sizeof(Elf32_Ehdr);

    for (int i = 1; i < st->nbSec; i++) {

        Elf32_Shdr *s = &st->headers[i];

        if (s->sh_type != SHT_NOBITS) off = align(off, read32(s->sh_addralign,be));
        if (s->sh_type == SHT_REL){
            char* name = st->shstrtab + read32(s->sh_name,be);
            for (int j = 0; j < relTab.size; j++){
                if(strcmp(name,relTab.relocations[j].name_reloc)==0) relTab.relocations[j].off=off;
            }  
        }
        s->sh_offset = read32(off,be);
        if (s->sh_type != SHT_NOBITS) off += read32(s->sh_size,be);
    }

    st->off = align(off, 4);
    ehdr->e_shoff = read32(st->off,be);
    ehdr->e_shnum = read16(st->nbSec,be);
}

