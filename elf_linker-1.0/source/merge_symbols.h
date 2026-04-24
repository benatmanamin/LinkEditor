#ifndef __MERGE_SYMBOLS_H__
#define __MERGE_SYMBOLS_H__

#include <elf.h>
#include <stdio.h>
#include "afficheTdS.h"
#include "affiche_table_sections.h"

int is_defined (const Elf32_Sym *s, int be);
int get_size (SectionTable sections, char *name, int be);
SymbolsTable mergeSymbolsTables( SymbolsTable sym1, SymbolsTable sym2, SectionTable* sections ,SectionTable sections1, SectionTable sections2 ,int be);
int does_contain_main(SymbolsTable s, int be);


SymbolsTable mergeSymbolsTables(
    SymbolsTable sym1,
    SymbolsTable sym2,
    SectionTable* sections,
    SectionTable sections1,
    SectionTable sections2,
    int be 
);

void free_sym(SymbolsTable *sym);


#endif
