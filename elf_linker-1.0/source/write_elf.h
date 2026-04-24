#ifndef __WRITE_ELF_H__
#define __WRITE_ELF_H__

#include <elf.h>
#include <stdio.h>
#include "affiche_table_sections.h"

typedef struct {
    uint8_t* buffer;
    int size;  
} ElfBuffer;

ElfBuffer copy_elf (Elf32_Ehdr header, SectionTable sections, int be);
void write_elf (ElfBuffer elfBuffer, char *file_name);

#endif
