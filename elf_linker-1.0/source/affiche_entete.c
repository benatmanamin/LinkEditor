#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <elf.h>
#include "Utils.h"
#include "affiche_entete.h"

// Class
const char* get_elf_class(unsigned char class) {
    switch (class) {
        case 1: return "ELF32";
        case 2: return "ELF64";
        default: return "Unknown";
    }
}

// Data
const char* get_elf_endianness(unsigned char data) {
    switch (data) {
    	case 0: return "Invalid data encoding";
        case 1: return "2's complement, little Endian";
        case 2: return "2's complement, big Endian";
        default: return "Unknown";
    }
}

// Version
const char* get_elf_version(Elf32_Word version) {
    switch (version) {
        case 1: return "1 (current)";
        case 2: return "0 (Invalid)";
        default: return "Unknown";
    }
}

// Type
const char* get_elf_type(Elf32_Half type) {
    switch (type) {
        case 0: return "No file type (ET_NONE)";
        case 1: return "REL (Relocatable file)";
        case 2: return "Executable file (ET_EXEC)";
        case 3: return "Shared object file (ET_DYN)";
        case 4: return "Core file (ET_CORE)";
        case 0xff00: return "Processor-specific type (ET_LOPROC)";
        case 0xffff: return "Processor-specific type (ET_HIPROC)";
        default: return "Unknown type";
    }
}

// Machine
const char* get_elf_machine(uint16_t machine) {
    switch (machine) {
        case 0x00: return "No specific machine (ET_NONE)";
        case 0x02: return "SPARC";
        case 0x03: return "Intel 80386";
        case 0x08: return "MIPS";
        case 0x14: return "PowerPC";
        case 0x16: return "PowerPC64";
        case 0x28: return "ARM";
        case 0x2A: return "SuperH";
        case 0x32: return "IA-64";
        case 0x3E: return "Advanced Micro Devices X86-64";
        case 0xB7: return "AArch64 (ARM64)";
        case 0xF3: return "RISC-V";
        case 0x183: return "Texas Instruments TMS320C6000";
        case 0x04: return "Motorola 68000 (M68k)";
        case 0x06: return "Intel 80860";
        case 0x07: return "MIPS RS3000";
        case 0x24: return "Alpha (DEC)";
        case 0x66: return "STMicroelectronics ST9+";
        case 0x67: return "STMicroelectronics ST7";
        case 0x68: return "Motorola MC68HC16";
        case 0x69: return "Motorola MC68HC11";
        case 0x6A: return "Motorola MC68HC08";
        case 0x6B: return "Motorola MC68HC05";
        case 0x8C: return "Zilog Z80";
        case 0x9026: return "MicroBlaze";
        case 0x9041: return "Renesas RX";
        case 0xB9: return "OpenRISC";
        case 0xDC: return "Microchip PIC32";
        default: return "Unknown machine type";
    }
}

// read the header and change endian if not compataible with the system 
Elf32_Ehdr read_header(FILE* file){

    Elf32_Ehdr header;
    size_t header_size = sizeof(Elf32_Ehdr);

    if (fseek(file, 0, SEEK_SET) != 0) {
        perror("Erreur de positionnement");
        exit(EXIT_FAILURE);
    }

    if (fread(&header, 1, header_size, file) != header_size) {
        perror("Erreur de lecture de l'en-tete ELF32\n");
        exit(EXIT_FAILURE);
    }
    
    return header;
}

// affichage 
void display_header(Elf32_Ehdr header , int be){

    printf("ELF Header:\n");
    printf("  Magic:   "); 
    //magic 
    for (int i = 0; i < 16; i++) {
        printf("%02x ", header.e_ident[i]);
    }
    printf("\n");
    
    printf("  Class:                             %s\n", get_elf_class(header.e_ident[EI_CLASS]));
    printf("  Data:                              %s\n", get_elf_endianness(header.e_ident[EI_DATA]));
    printf("  Version:                           %s\n", get_elf_version(read32(header.e_version , be)));
    printf("  Type:                              %s\n", get_elf_type(read16(header.e_type , be)));
    printf("  Machine:                           %s\n", get_elf_machine(read16(header.e_machine,be)));
    printf("  Entry point address:               0x%x\n", read32(header.e_entry,be));
    printf("  Start of program headers:          %u (bytes into file)\n", read32(header.e_phoff,be));
    printf("  Start of section headers:          %u (bytes into file)\n", read32(header.e_shoff,be));
    printf("  Flags:                             0x%x, Version5 EABI\n", read32(header.e_flags,be));
    printf("  Size of this header:               %d (bytes)\n", read16(header.e_ehsize,be));
    printf("  Size of program headers:           %d (bytes)\n", read16(header.e_phentsize,be));
    printf("  Number of program header:          %d\n", read16(header.e_phnum,be));
    printf("  Size of section header:            %d (bytes)\n", read16(header.e_shentsize,be));
    printf("  Number of section header:          %d\n", read16(header.e_shnum,be));
    printf("  Section header string table index: %d\n", read16(header.e_shstrndx,be));
}
