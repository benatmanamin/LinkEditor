#ifndef __AFFICHE_TABLE_SECTIONS_H__
#define __AFFICHE_TABLE_SECTIONS_H__

#include <elf.h>
#include <stdio.h>

typedef struct {
    Elf32_Shdr *headers;    // Section_header
    char *shstrtab;         // StringTable
    int size_shstrtab;
    int nbSec;           // Number of sections
    Elf32_Off off;
    char** content;
}SectionTable;

const char *section_type_str (uint32_t type);
const char *section_flags_str (uint32_t flags);

char** read_section_content(FILE* file, Elf32_Shdr* shdr , int nbSec , int be);
// Read the sections table
SectionTable read_sections_table(FILE *file , Elf32_Ehdr header , int be);
char* get_section_name(SectionTable sections , int i , int be);
Elf32_Section get_section_idx(SectionTable sections , char* name , int be);
void print_one_section (int idx, const Elf32_Shdr *sh, const char *name , int be );
void print_sections_table(SectionTable sections, int be);
void free_section_table(SectionTable *sections, int be);



#endif
