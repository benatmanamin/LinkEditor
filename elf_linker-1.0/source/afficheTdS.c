#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>
#include "Utils.h"
#include "affiche_sections.h"
#include "affiche_entete.h"
#include "affiche_table_sections.h"
#include "afficheTdS.h"


// Convertit le lien (Bind) du symbole en chaîne
const char* bind(unsigned char bind) {
    switch(bind) {
        case STB_LOCAL:  return "LOCAL";
        case STB_GLOBAL: return "GLOBAL";
        case STB_WEAK:   return "WEAK";
        default: return "UNKNOWN";
    }
}

// Convertit le type de symbole en chaîne
const char* type(unsigned char type) {
    switch(type) {
        case STT_NOTYPE: return "NOTYPE";
        case STT_OBJECT: return "OBJECT";
        case STT_FUNC:   return "FUNC";
        case STT_SECTION:return "SECTION";
        case STT_FILE:   return "FILE";
        default: return "UNKNOWN";
    }
}

// Convertit la visibilité du symbole en chaîne
const char* vis(unsigned char vis) {
    switch(vis & 0x3) {
        case STV_DEFAULT: return "DEFAULT";
        case STV_INTERNAL:return "INTERNAL";
        case STV_HIDDEN:  return "HIDDEN";
        case STV_PROTECTED:return "PROTECTED";
        default: return "UNKNOWN";
    }
}


// Convertit la visibilité du symbole en chaîne

const char* shndx(uint16_t shndx) {
    switch(shndx) {
        case SHN_UNDEF: return "UND";
        case SHN_ABS:   return "ABS";
        case SHN_COMMON:return "COM";
        default: return NULL;
    }
}


// Localise et prépare la table des symboles et la table des noms associée
SymbolsTable read_symbols_table(FILE *file , Elf32_Ehdr header , SectionTable sections , int be) {
    SymbolsTable sym;
    
    sym.symbols = NULL;
    sym.nbSymbols = 0;
    sym.names = NULL;
    sym.size_names = 0;

    Elf32_Sym *symbols = NULL;
    char* names = NULL;
    int size = 0;
    int size_names = 0;
    int found = 0;

    for (int i = 0; i <sections.nbSec; i++) {
        if (read32(sections.headers[i].sh_type,be) == SHT_SYMTAB) {
            symbols = (Elf32_Sym *) sections.content[i];
            size = read32(sections.headers[i].sh_size,be);
            
            // On récupère l'index de la table des chaînes associée (sh_link)
            uint32_t link = read32(sections.headers[i].sh_link, be);
            
            if (link < (uint32_t)sections.nbSec) {
                names = sections.content[link];
                size_names = read32(sections.headers[link].sh_size,be);
                found = 1;
                break;
            }
            
        }
    }

    if (found) {
        int nbSymbols =  size / sizeof(Elf32_Sym);
        sym.symbols=symbols;
        sym.nbSymbols=nbSymbols;
        sym.names=names;
        sym.size_names=size_names;
    }
    else {
        // afficher un message si aucune table n'est trouvée
        fprintf(stderr, "Warning: No symbol table (SHT_SYMTAB) found in ELF file.\n");
        exit(EXIT_FAILURE);
    }

    return sym;
    
}

// Affiche le contenu de la table des symboles formaté comme readelf
void print_symbols_table(SymbolsTable sym , SectionTable sections , int be){

    if(sym.nbSymbols==0){
        printf("\nThere is no symbols Table\n");
        return;
    }

    printf("\nSymbol table '.symtab' contains %d entries:\n", sym.nbSymbols);
    printf("   Num:    Value  Size Type      Bind   Vis      Ndx Name\n");

    for (int i = 0; i < sym.nbSymbols; i++) {
        Elf32_Sym s = sym.symbols[i];
        char ndx_buf[32];
        Elf32_Section st_shndx = read16(s.st_shndx,be);
        const char* shndx_str = shndx(st_shndx);
        if (shndx_str)
            strncpy(ndx_buf, shndx_str, sizeof(ndx_buf));
        else
            snprintf(ndx_buf, sizeof(ndx_buf), "%u", st_shndx);

        const char *sym_name;
        if (ELF32_ST_TYPE(s.st_info) == STT_SECTION) {
            sym_name = sections.shstrtab + read32(sections.headers[st_shndx].sh_name,be);
        } else {
            sym_name = sym.names + read32(s.st_name,be);
        }

        printf("%6d: %08x %5u %-9s %-6s %-8s %3s %s\n",
               i,
               read32(s.st_value,be),
               read32(s.st_size,be),
               type(ELF32_ST_TYPE(s.st_info)),
               bind(ELF32_ST_BIND(s.st_info)),
               vis(s.st_other),
               ndx_buf,
               sym_name);
    }

}


