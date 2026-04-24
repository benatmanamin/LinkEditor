#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <elf.h>
#include "Utils.h"
#include "affiche_entete.h"
#include "affiche_table_sections.h"


// Convertit le type numérique de section en chaîne lisible
const char* section_type_str(uint32_t type) {
    switch (type) {
        case SHT_NULL:     return "NULL";
        case SHT_PROGBITS: return "PROGBITS";
        case SHT_SYMTAB:   return "SYMTAB";
        case SHT_STRTAB:   return "STRTAB";
        case SHT_RELA:     return "RELA";
        case SHT_HASH:     return "HASH";
        case SHT_DYNAMIC:  return "DYNAMIC";
        case SHT_NOTE:     return "NOTE";
        case SHT_NOBITS:   return "NOBITS";
        case SHT_REL:      return "REL";
        case SHT_SHLIB:    return "SHLIB";
        case SHT_DYNSYM:   return "DYNSYM";
        case SHT_ARM_ATTRIBUTES:  return "ARM_ATTRIBUTES";
        default:           return "UNKNOWN";
    }
}

// Convertit les drapeaux (flags) en une chaîne de caractères (ex: WAX)
const char* section_flags_str(uint32_t flags) {
    static char buf[16];
    int i = 0;

    if (flags & SHF_WRITE)     buf[i++] = 'W';
    if (flags & SHF_ALLOC)     buf[i++] = 'A';
    if (flags & SHF_EXECINSTR) buf[i++] = 'X';
    if (flags & SHF_MERGE)     buf[i++] = 'M';
    if (flags & SHF_STRINGS)   buf[i++] = 'S';
    if (flags & SHF_INFO_LINK) buf[i++] = 'I';
    if (flags & SHF_LINK_ORDER)buf[i++] = 'L';
    if (flags & SHF_GROUP)     buf[i++] = 'G';
    if (flags & SHF_TLS)       buf[i++] = 'T';

    buf[i] = '\0';
    return buf;
}

// Alloue et lit le contenu brut de toutes les sections du fichier
char** read_section_content(FILE* file, Elf32_Shdr* shdr , int nbSec , int be) {
    char** content = malloc(nbSec*sizeof(char*));
    if (!content){
        perror("malloc of content\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < nbSec; i++)
    {
        char* data = malloc(read32(shdr[i].sh_size,be));
        if (!data){
            perror("malloc of section content\n");
            exit(EXIT_FAILURE);
        }
        if (fseek(file,read32(shdr[i].sh_offset,be), SEEK_SET)!= 0) {
            perror("Erreur de positionnement\n");
            exit(EXIT_FAILURE);
        }
        if (fread(data, 1,read32(shdr[i].sh_size,be), file) != read32(shdr[i].sh_size,be)) {
            perror("Erreur de lecture du contenu\n");
            exit(EXIT_FAILURE);
        } 
        content[i]=data;
    }
    return content;
    
}


// Lit la table des en-tetes de section et initialise la structure SectionTable
SectionTable read_sections_table(FILE *file , Elf32_Ehdr header , int be){

    SectionTable sections;

    Elf32_Half e_shnum = read16(header.e_shnum,be);
    Elf32_Off e_shoff = read32(header.e_shoff,be);

    Elf32_Shdr * shdrs = malloc(e_shnum * sizeof(Elf32_Shdr));
    if (!shdrs){
        perror("echec malloc shdrs\n");
        exit(EXIT_FAILURE);
    }

    if (fseek(file , e_shoff, SEEK_SET)!= 0) {
        perror("Erreur de positionnement\n");
        exit(EXIT_FAILURE);
    }
    
    if (fread(shdrs, sizeof(Elf32_Shdr), e_shnum, file) != e_shnum) {
        perror("Erreur de lecture de l'en-tete section ELF32\n");
        exit(EXIT_FAILURE);
    }


    // Lecture table des noms 
    Elf32_Shdr shstr = shdrs[read16(header.e_shstrndx,be)];
    int size_shstrtab = read32(shstr.sh_size,be);
    char *shstrtab = malloc(size_shstrtab);
    if(!shstrtab){
        perror("Erreur d'allocation de shstrtab dans affiche_table_sections\n");
        exit(EXIT_FAILURE);
    }
    if (fseek(file, read32(shstr.sh_offset,be), SEEK_SET)!= 0){
        perror("Erreur de positionnement\n");
        exit(EXIT_FAILURE);
    }
    if (fread(shstrtab, 1, size_shstrtab, file) != size_shstrtab){
       perror("Erreur de lecture du contenu de shstrtab");
       exit(EXIT_FAILURE);
    }

  

    // Nb de sections
    int size = e_shnum;

    // Offset + reste des attributs de "sections":
    Elf32_Off offset = e_shoff;
    sections.headers=shdrs;
    sections.shstrtab=shstrtab;
    sections.nbSec=size;
    sections.off=offset;
    sections.size_shstrtab=size_shstrtab;
    sections.content=read_section_content(file,shdrs,sections.nbSec,be);

    return sections;
}

// Récupère le nom d'une section spécifique via son index
char* get_section_name(SectionTable sections , int i , int be){
    char *name = sections.shstrtab + read32(sections.headers[i].sh_name,be);
    return name;
}

// Trouve l'index d'une section à partir de son nom
Elf32_Section get_section_idx(SectionTable sections , char* name , int be){
    for (int i = 0; i < sections.nbSec; i++)
    {
        if(strcmp(get_section_name(sections,i,be),name)==0) return i;
    }
    return 0;  
}

// Affiche les détails d'une seule ligne d'en-tete de section
void print_one_section(int idx, const Elf32_Shdr *sh, const char *name , int be) {
    printf(
        "  [%2d] %-16s %-15s %08x %06x %06x %02x %3s %2d %3d %2d\n",
        idx,
        name,
        section_type_str(read32(sh->sh_type,be)),
        read32(sh->sh_addr,be),
        read32(sh->sh_offset,be),
        read32(sh->sh_size,be),
        read32(sh->sh_entsize,be),
        section_flags_str(read32(sh->sh_flags,be)),
        read32(sh->sh_link,be),
        read32(sh->sh_info,be),
        read32(sh->sh_addralign,be)
    );
}



// Affiche l'intégralité de la table des sections
void print_sections_table(SectionTable sections , int be) {

    printf("There are %d section headers, starting at offset 0x%x:\n\n",
           sections.nbSec, sections.off);

    printf("  [Nr] %-16s %-15s %-8s %-6s %-6s %-2s %-3s %-2s %-3s %-2s\n",
           "Name", "Type", "Addr", "Off", "Size", "ES", "Flg", "Lk", "Inf", "Al");

    for (int i = 0; i < sections.nbSec; i++) {
        print_one_section(i, &sections.headers[i], get_section_name(sections,i,be) , be);
    }
    printf("Key to Flags:\n"
        "W (write), A (alloc), X (execute), M (merge), S (strings), I (info),\n"
        "L (link order), O (extra OS processing required), G (group), T (TLS),\n"
        "C (compressed), x (unknown), o (OS specific), E (exclude),\n"
        "D (mbind), y (purecode), p (processor specific)\n");
}



void free_section_table(SectionTable *sec, int be){
    for (int i=0; i<sec->nbSec; i++) if(sec->content[i] && read32(sec->headers->sh_size,be)>0) free(sec->content[i]);
    free(sec->content);
    free(sec->shstrtab);
    free(sec->headers);
    sec->nbSec = 0;
    sec->size_shstrtab = 0;
}


