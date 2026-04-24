#ifndef __AFFICHE_ENTETE_H__
#define __AFFICHE_ENTETE_H__

#include <elf.h>
#include <stdio.h>


// Class
const char *get_elf_class (unsigned char class);

// Endianness
const char *get_elf_endianness (unsigned char data);

// Version 
const char *get_elf_version (Elf32_Word version);

// Type
const char *get_elf_type (Elf32_Half type);

// Machine
const char *get_elf_machine (uint16_t machine);

// read and change endian if not compataible with the system 
Elf32_Ehdr read_header(FILE* file);

// affichage 
void display_header (Elf32_Ehdr header , int be);

#endif
