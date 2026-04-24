#ifndef __MERGE_RELOC_H__
#define __MERGE_RELOC_H__

#include <elf.h>
#include <stdio.h>
#include "afficheTdS.h"
#include "affiche_table_sections.h"
#include "affiche_reloc.h"

Relocations mergeRelocations(
    Relocations r1, Relocations r2, 
     SymbolsTable sym2, int offsetAdj, 
     uint8_t* content2,int be
);

RelocationTable mergeRelocationsTable(
    RelocationTable relTab1, RelocationTable relTab2, 
    SectionTable sections, SectionTable sections1,SectionTable sections2, 
    SymbolsTable sym2 ,int be
);


void free_reloc(RelocationTable *relTab);

#endif
