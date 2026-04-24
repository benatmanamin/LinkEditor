#include <stdio.h>
#include <stdlib.h>
#include <elf.h>
#include <unistd.h> 
#include <string.h>
#include "affiche_entete.h"
#include "affiche_table_sections.h"
#include "affiche_sections.h"
#include "afficheTdS.h"
#include "affiche_reloc.h"
#include "Utils.h"

extern char *optarg;
extern int optind;

int main(int argc, char *argv[]) {
    int opt;
    FILE *file = NULL;
    char *section_arg = NULL;

    if (argc == 2 && strcmp(argv[1], "-help") == 0) {
        printf("\nLes Options :\n");
        printf("  -h : affichage de l'en-tête\n");
        printf("  -S : affichage de la table des sections\n");
        printf("  -s : affichage de la table des symboles\n");
        printf("  -r : affichage des tables de relocations\n");
        printf("  -x <section> : affichage du contenu d’une section\n\n");
        return 0;
    }

    if (argc < 3) {
        fprintf(stderr, "Erreur : format incorrect\n");
        fprintf(stderr, "Usage : ./ReadElf <options> <fichier>\n");
        return EXIT_FAILURE;
    }

    /* parse options */
    while ((opt = getopt(argc, argv, "hSsrx:")) != -1) {
        /* rien à faire ici, juste parcourir les options pour atteindre optind */
    }

    /* le fichier ELF doit être après les options */
    if (optind >= argc) {
        fprintf(stderr, "Erreur : fichier ELF manquant\n");
        exit(EXIT_FAILURE);
    }

    file = fopen(argv[optind], "rb");
    if (!file) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    Elf32_Ehdr header = read_header(file);
    int be = (system_endian() == get_endian(&header));
    SectionTable sections = read_sections_table(file, header, be);

    /* remettre optind à 1 pour retraitement des options */
    optind = 1;
    while ((opt = getopt(argc, argv, "hSsrx:")) != -1) {
        switch (opt) {
            case 'h':
                display_header(header, be);
                break;
            case 'S':
                print_sections_table(sections, be);
                break;
            case 's': {
                SymbolsTable sym = read_symbols_table(file, header, sections, be);
                print_symbols_table(sym, sections, be);
                break;
            }
            case 'r': {
                SymbolsTable sym = read_symbols_table(file, header, sections, be);
                RelocationTable rel = read_relocations(file, header, sections, be);
                print_relocations(rel, sym, sections, be);
                break;
            }
            case 'x':
                section_arg = optarg;
                print_sections(sections, section_arg, be);
                break;
            default:
                fprintf(stderr, "Option invalide\n");
                fclose(file);
                exit(EXIT_FAILURE);
        }
    }

    free(sections.headers);
    free(sections.shstrtab);
    fclose(file);

    return 0;
}

