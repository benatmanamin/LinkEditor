#ifndef __AFFICHE_RELOC_H__
#define __AFFICHE_RELOC_H__

#include <elf.h>
#include <stdio.h>
#include "afficheTdS.h"
#include "affiche_table_sections.h"

typedef struct {

    Elf32_Rel *rel;          //Relocation
    int nbRel;               //number of relocation
    char* name_reloc;              //Relocations section name
    Elf32_Off off;           //Relocations offset

}Relocations;

typedef struct{
    Relocations* relocations;
    int capacity;
    int size;
}RelocationTable;

/*  Relocation Type  */
const char *get_type_rel (unsigned int type);
                                    
/*  Read relocations */
RelocationTable read_relocations(FILE *file, Elf32_Ehdr header,SectionTable sections, int be );

/* print relocations */
void print_relocations(RelocationTable relocations, SymbolsTable sym , SectionTable sections,int be);

#endif
