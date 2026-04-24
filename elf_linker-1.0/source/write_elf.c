#include <stdio.h>
#include <stdlib.h>
#include <elf.h>
#include <string.h>

#include "affiche_entete.h"
#include "affiche_table_sections.h"
#include "affiche_sections.h"
#include "afficheTdS.h"
#include "affiche_reloc.h"
#include "merge_sections.h"
#include "merge_symbols.h"
#include "merge_reloc.h"
#include "write_elf.h"
#include "Utils.h"


ElfBuffer copy_elf(Elf32_Ehdr header , SectionTable sections , int be){

    ElfBuffer elfBuffer;
    int size = sections.off + sections.nbSec * sizeof(Elf32_Shdr);
    uint8_t* buffer = malloc(size);
    if (!buffer){
        perror("echec malloc buffer in write_elf\n");
        exit(EXIT_FAILURE);
    }
    memset(buffer, 0, size);

    // header
    memcpy(buffer, &header, sizeof(Elf32_Ehdr));  

    // sections
    for(int i=0; i<sections.nbSec; i++) {
        if(sections.content[i])
        memcpy(buffer + read32(sections.headers[i].sh_offset,be), sections.content[i], 
            read32(sections.headers[i].sh_size,be));
    }

    // SectionTable
    memcpy(buffer + sections.off, sections.headers, 
        sections.nbSec * sizeof(Elf32_Shdr));
    
    elfBuffer.buffer=buffer;
    elfBuffer.size=size;
    return elfBuffer;
}


void write_elf(ElfBuffer elfBuffer , char* file_name){
    FILE* out = fopen(file_name, "wb");
    fwrite(elfBuffer.buffer, 1, elfBuffer.size, out);
    fclose(out);
    free(elfBuffer.buffer);
}




int main(int argc, char* argv[]) {

    FILE* file1 = fopen (argv[1],"rb");
    if (!file1) {
        perror("fopen1");
        exit(EXIT_FAILURE);
    }
    FILE* file2 = fopen (argv[2],"rb");
    if (!file2) {
        perror("fopen2");
        exit(EXIT_FAILURE);
    }
    int n=1;
    Elf32_Ehdr header1 = read_header(file1);
    Elf32_Ehdr header2 = read_header(file2);
    Elf32_Ehdr header = header1;
    int be = system_endian()==get_endian(&header1);
    SectionTable sections1 = read_sections_table(file1,header1,be);
    SectionTable sections2 = read_sections_table(file2,header2,be);

    SymbolsTable symbols1 = read_symbols_table(file1,header1,sections1,be);
    SymbolsTable symbols2 = read_symbols_table(file2,header2,sections2,be);

    SectionTable sections;
    RelocationTable relTab;

    if (does_contain_main(symbols2, be)){
        n = 0;
    }

    if (n){
         sections = mergeSectionsTables(sections1,sections2,&header,be);
         mergeSymbolsTables(symbols1,symbols2,&sections,sections1,sections2,be);

    }
    else {
         sections =mergeSectionsTables(sections2,sections1,&header,be);
         mergeSymbolsTables(symbols2,symbols1,&sections,sections2,sections1,be);

    }

    RelocationTable relTab1 = read_relocations(file1,header1,sections1,be);
    RelocationTable relTab2 = read_relocations(file2,header2,sections2,be);
    if (n){
        relTab =mergeRelocationsTable(relTab1,relTab2,sections,sections1,sections2,symbols2,be) ;
    }
    else {
        relTab =mergeRelocationsTable(relTab2,relTab1,sections,sections2,sections1,symbols1,be);
    }
    recompute_offsets(&sections,&header,relTab,be);
    ElfBuffer elfBuffer = copy_elf(header,sections,be);
    write_elf(elfBuffer,"write_out.o");

    //free à ajouter après pendant l'optimisation

    fclose(file1); fclose(file2);
    return 0;
}
