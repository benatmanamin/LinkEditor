#ifndef __AFFICHETDS_H__
#define __AFFICHETDS_H__

#include <elf.h>
#include <stdio.h>

typedef struct {
    Elf32_Sym *symbols;     // Symbols ELF32
    int nbSymbols;          // Number of Symbols
    char *names;            // String table names 
    int size_names;
} SymbolsTable;

const char *bind (unsigned char bind);
const char *type (unsigned char type);
const char *vis (unsigned char vis);
const char *shndx (uint16_t shndx);

// read symbols table
SymbolsTable read_symbols_table(FILE *file , Elf32_Ehdr header, SectionTable sections , int be );

void print_symbols_table(SymbolsTable sym, SectionTable sections , int be);

#endif
