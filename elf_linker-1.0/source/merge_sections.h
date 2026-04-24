#ifndef __MERGE_SECTIONS_H__
#define __MERGE_SECTIONS_H__

#include <elf.h>
#include <stdio.h>
#include "afficheTdS.h"
#include "affiche_table_sections.h"

uint32_t align(uint32_t value, uint32_t align_val);
int add_shstr (char *tab, int *size, const char *name);
SectionTable mergeSectionsTables(SectionTable sections1, SectionTable sections2 ,Elf32_Ehdr* header , int be);
void recompute_offsets (SectionTable *st, Elf32_Ehdr *ehdr, RelocationTable relTab,int be);

#endif
