#include <stdio.h>
#include <stdlib.h>
#include <elf.h>
#include "Utils.h"
#include "Utils.h"
#include "affiche_sections.h"
#include "affiche_entete.h"
#include "affiche_table_sections.h"
#include "afficheTdS.h"
#include "affiche_reloc.h"

// Retourne le nom du type de relocalisation spécifique à l'architecture ARM
const char* get_type_rel(unsigned int type) {
    switch (type) {
        case 0:  return "R_ARM_NONE";
        case 1:  return "R_ARM_PC24";
        case 2:  return "R_ARM_ABS32";
        case 3:  return "R_ARM_REL32";
        case 10: return "R_ARM_THM_CALL";
        case 28: return "R_ARM_CALL";
        case 29: return "R_ARM_JUMP24";
        case 30: return "R_ARM_THM_JUMP24";
        case 40: return "R_ARM_V4BX";
        default: return "UNKNOWN";
    }
}


// Parcourt les sections pour identifier et stocker toutes les tables de relocalisation (SHT_REL)
RelocationTable read_relocations(FILE *file, Elf32_Ehdr header ,SectionTable sections, int be){

    RelocationTable relTab;
    relTab.capacity=5;
    relTab.relocations = malloc(relTab.capacity*sizeof(Relocations));
    if(!relTab.relocations){
        perror("malloc of relTab\n");
        exit(EXIT_FAILURE);
    }
    relTab.size=0;

    for (int i = 0; i < sections.nbSec; i++) {
        if (read32(sections.headers[i].sh_type,be) == SHT_REL){

            Elf32_Shdr *rel_hdr = &sections.headers[i];
            Elf32_Rel *rel = (Elf32_Rel*) sections.content[i];

            relTab.relocations[relTab.size].nbRel = read32(rel_hdr->sh_size,be) / sizeof(Elf32_Rel);
            relTab.relocations[relTab.size].rel = rel;
            relTab.relocations[relTab.size].off = read32(rel_hdr->sh_offset,be);
            relTab.relocations[relTab.size].name_reloc = (read32(rel_hdr->sh_name,be) != 0) ? sections.shstrtab + read32(rel_hdr->sh_name,be) : "<unnamed>";

            relTab.size++;
            if(relTab.size==relTab.capacity){
                relTab.capacity*=2; // check if null:
                relTab.relocations=realloc(relTab.relocations,2*relTab.capacity*sizeof(Relocations));
                if(!relTab.relocations && 2*relTab.capacity*sizeof(Relocations)!=0){
                    perror("realloc of relTab.relocations");
                    exit(EXIT_FAILURE);
                }
            }
        }

    }
    return relTab;
    
}


// Affiche les tables de relocalisation et résout les noms des symboles associés
void print_relocations(RelocationTable relTab , SymbolsTable sym, SectionTable sections ,int be){

    if(relTab.size==0){
        printf("\nThere are no relocations in this file.\n");
        return;
    }
    for(int i=0 ; i<relTab.size;i++){
        /* Affichage complet comme readelf */
        printf("\nRelocation section '%s' at offset 0x%x contains %d entries:\n",
                relTab.relocations[i].name_reloc,
                relTab.relocations[i].off,
                relTab.relocations[i].nbRel);
        printf(" Offset     Info    Type           Sym.Value  Sym. Name\n");

        //Relocations

        for (int j = 0; j < relTab.relocations[i].nbRel; j++) {
            int sym_idx  = ELF32_R_SYM(read32(relTab.relocations[i].rel[j].r_info,be));
            int type     = ELF32_R_TYPE(read32(relTab.relocations[i].rel[j].r_info,be));
            unsigned int r_info = read32(relTab.relocations[i].rel[j].r_info,be);
            Elf32_Sym s = sym.symbols[sym_idx];

            const char *name = (ELF32_ST_TYPE(s.st_info)!=STT_SECTION) 
                                    ? sym.names + read32(sym.symbols[sym_idx].st_name,be) 
                                    : get_section_name(sections,read16(s.st_shndx,be),be);
            unsigned int sym_val = (sym_idx != STN_UNDEF) ? read32(sym.symbols[sym_idx].st_value,be) : 0;

            if (sym_idx != STN_UNDEF)
                printf("%08x  %08x %-14s   %08x   %s\n",
                        read32(relTab.relocations[i].rel[j].r_offset,be),
                        r_info,
                        get_type_rel(type),
                        sym_val,
                        name);
            else
                printf("%08x  %08x %-14s\n",
                        read32(relTab.relocations[i].rel[j].r_offset,be),
                        r_info,
                        get_type_rel(type));
        }
    }
}
