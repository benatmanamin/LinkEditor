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
#include "Utils.h"

/* Vérifie si un symbole est défini  
 * pour savoir s'il faut appliquer un ajustement d'adresse. */
int is_defined(const Elf32_Sym *s , int be) {
    return read16(s->st_shndx,be) != SHN_UNDEF &&
           read16(s->st_shndx,be) < SHN_LORESERVE;
}

/* Récupère la taille d'une section par son nom dans une table donnée.
 * Utilisé pour calculer l'offset d'ajustement du Fichier 2. */
int get_size(SectionTable sections , char* name , int be){
    int size =0;
    for(int i=0;i<sections.nbSec;i++){
        if(strcmp(name,get_section_name(sections,i,be))==0){
            size = read32(sections.headers[i].sh_size,be);
            break;
        }
    }
    return size;
}

/* Tableaux de Mapping : Lien vital entre anciens et nouveaux index.
 * sym_mapping[ancien_index] = nouvel_index_dans_table_fusionnée. */
int *sym_mapping1 ;  
int *sym_mapping2 ;  

SymbolsTable mergeSymbolsTables(
    SymbolsTable sym1,
    SymbolsTable sym2,
    SectionTable* sections,
    SectionTable sections1,
    SectionTable sections2,
    int be 
) {
    SymbolsTable out;

    // Allocation : la table finale ne dépassera jamais la somme des deux fichiers
    out.symbols = calloc(sym1.nbSymbols + sym2.nbSymbols,sizeof(Elf32_Sym));
    out.names = calloc(1,sym1.size_names+sym2.size_names);
    out.nbSymbols = 0;
    int strOff = 1;                 
    out.names[0] = '\0'; // Premier caractère de strtab est toujours null

    // Initialisation des mappings indispensables pour l'Étape 8 (Réimplantations)
    sym_mapping1 = calloc(sym1.nbSymbols,sizeof(int)); 
    sym_mapping2 = calloc(sym2.nbSymbols,sizeof(int)); 

    //verification des allocations
    if (!(out.symbols && out.names && sym_mapping1 && sym_mapping2)){
        perror("echec calloc dans merge_symbols\n");
        exit(EXIT_FAILURE);
    }

    /* Symbole NULL (index 0) */
    Elf32_Sym nullSym = {0};
    out.symbols[out.nbSymbols++] = nullSym;

    // On fusionne les symboles représentant les sections elles-memes.
    for (int pass = 0; pass < 2; pass++) {

        SymbolsTable in = (pass == 0) ? sym1 : sym2;

        for (int i = 1; i < in.nbSymbols; i++) {

            Elf32_Sym s = in.symbols[i];
            if (ELF32_ST_TYPE(s.st_info) != STT_SECTION) continue;
            char* name = (pass==0) ? get_section_name(sections1,read16(s.st_shndx,be),be) : get_section_name(sections2,read16(s.st_shndx,be),be);

            // eviter les doublons de section dans la table finale
            int j = 1;
            for (j = 1; j < out.nbSymbols; j++) {
                Elf32_Section shndx = read16(out.symbols[j].st_shndx,be);
                if (get_section_idx(*sections,name,be) == shndx) {
                    break;
                }
            }
            if(j!=out.nbSymbols){
                if(pass==0) sym_mapping1[i] = j;
                else sym_mapping2[i] = j;
                continue;
            }

            // Ajout d'un nouveau symbole de section et mise à jour de son index de section 
            Elf32_Sym ns = s;
            ns.st_shndx=read16(get_section_idx(*sections,name,be),be);
            
            out.symbols[out.nbSymbols] = ns;
            if(pass==0) sym_mapping1[i] = out.nbSymbols++;
            else sym_mapping2[i] = out.nbSymbols++;
        }
    }

    /* Deux passes : fichier 1 puis fichier 2
    Les symboles locaux restent locaux et ne sont pas résolus entre fichiers.*/
    for (int pass = 0; pass < 2; pass++) {

        SymbolsTable in = (pass == 0) ? sym1 : sym2;

        for (int i = 1; i < in.nbSymbols; i++) {
            Elf32_Sym s = in.symbols[i];
            // On ignore les globaux et les sections déjà traitées
            if (ELF32_ST_BIND(s.st_info) != STB_LOCAL || ELF32_ST_TYPE(s.st_info) == STT_SECTION) continue;
            // Récupération du nom
            char* name = in.names + read32(s.st_name,be);

            /* adjustment : Si le symbole vient du fichier 2, sa valeur doit etre décalée 
            de la taille de la section correspondante dans le fichier 1. */
            int adjustment = 0;

            if (pass == 1 && is_defined(&s,be)) {
                    char* section_name = get_section_name(sections2,read16(s.st_shndx,be),be);
                    adjustment = get_size(sections1,section_name,be);
            }

            
            Elf32_Sym ns = s;
            // Ajout nom
            int found = -1;
            for (int j = 1; j < out.nbSymbols; j++) {
                if (ELF32_ST_BIND(out.symbols[j].st_info) != STB_LOCAL || ELF32_ST_TYPE(out.symbols[j].st_info) == STT_SECTION) continue;
                const char *outName = out.names + read32(out.symbols[j].st_name,be);
                if (strcmp(outName, name) == 0) {
                    found = j;
                    break;
                }
            }
            if(found==-1){
                ns.st_name = read32(strOff,be);
                strcpy(out.names + strOff,name);
                strOff += strlen(name) + 1;
            }
            else ns.st_name = out.symbols[found].st_name;
            // Correction de l'adresse (Value + Offset du Fichier 1)
            if (is_defined(&s,be)) {
                ns.st_value=read32(ns.st_value,be);
                ns.st_value += adjustment; // Applique le décalage
                ns.st_value=read32(ns.st_value,be);
            }
            // mise a jour de l'index de section cible (shndx)
            int undef = (pass==0) ? ns.st_shndx>sections1.nbSec
                                  : ns.st_shndx>sections2.nbSec;
            if(! undef){
                ns.st_shndx = (pass==0) ? read16(get_section_idx(*sections,get_section_name(sections1,ns.st_shndx,be),be),be)
                                        : read16(get_section_idx(*sections,get_section_name(sections2,ns.st_shndx,be),be),be);
            }
            out.symbols[out.nbSymbols] = ns;
            if(pass==0) sym_mapping1[i] = out.nbSymbols++;
            else sym_mapping2[i] = out.nbSymbols++;
        }

    }

    //mise a jour de symtab.sh_info
    (*sections).headers[get_section_idx(*sections,".symtab",be)].sh_info=read32(out.nbSymbols,be);
    
    /* PASSE 3 : SYMBOLES GLOBAUX 
     * C'est ici que se fait la résolution (Lien entre fichiers). */
    for (int pass = 0; pass < 2; pass++) {

        SymbolsTable in = (pass == 0) ? sym1 : sym2;

        for (int i = 1; i < in.nbSymbols; i++) {
            Elf32_Sym s = in.symbols[i];
            if (ELF32_ST_BIND(s.st_info) != STB_GLOBAL) continue;
            // Récupération du nom
            char* name = in.names + read32(s.st_name,be);
            // On cherche si le global existe déjà (venant du fichier 1)
            int found = -1;
            for (int j = 1; j < out.nbSymbols; j++) {
                if (ELF32_ST_BIND(s.st_info) != STB_GLOBAL) continue;
                const char *outName = out.names + read32(out.symbols[j].st_name,be);
                if (strcmp(outName, name) == 0) {
                    found = j;
                    break;
                }
            }

            /* Nouvelle valeur */
            int adjustment = 0;

            if (pass == 1 && is_defined(&s,be)) {
                    char* section_name = get_section_name(sections2,read16(s.st_shndx,be),be);
                    adjustment = get_size(sections1,section_name,be);
            }

            if (found >= 0) {
                //GESTION DES CONFLITS GLOBAUX 
                if (is_defined(&s,be) && is_defined(&out.symbols[found],be)) {
                    fprintf(stderr, "Erreur: multiple definition of %s\n", name);
                    exit(EXIT_FAILURE);
                }

                // Si le nouveau est défini (et pas l'ancien), on le prend et on corrige sa valeur
                if (is_defined(&s,be)) {
                    Elf32_Sym ns = s;
                    ns.st_value=read32(ns.st_value,be);
                    ns.st_value += adjustment; 
                    ns.st_value=read32(ns.st_value,be);
                    
                    // On garde le nom qui est déjà dans la table de sortie
                    ns.st_name = out.symbols[found].st_name;
                    int undef = (pass==0) ? ns.st_shndx>sections1.nbSec
                                        : ns.st_shndx>sections2.nbSec;
                    if(! undef){
                        ns.st_shndx = (pass==0) ? read16(get_section_idx(*sections,get_section_name(sections1,ns.st_shndx,be),be),be)
                                                : read16(get_section_idx(*sections,get_section_name(sections2,ns.st_shndx,be),be),be);
                    }
                    out.symbols[found] = ns;
                    if(pass==0) sym_mapping1[i] = found;
                    else sym_mapping2[i] = found;
                }
                else{
                    sym_mapping2[i] = found;
                }
            } else {
                //NOUVEAU SYMBOLE
                Elf32_Sym ns = s;
                // Ajout nom
                ns.st_name = read32(strOff,be);
                strcpy(out.names + strOff,name);
                strOff += strlen(name) + 1;
                // Correction valeur
                if (is_defined(&s,be)) {
                    ns.st_value=read32(ns.st_value,be);
                    ns.st_value += adjustment; // Applique le décalage
                    ns.st_value=read32(ns.st_value,be);
                }

                // ns.st_shndx vers le nouvel index de section fusionné.
                int undef = (pass==0) ? ns.st_shndx>sections1.nbSec
                                    : ns.st_shndx>sections2.nbSec;
                if(! undef){
                    ns.st_shndx = (pass==0) ? read16(get_section_idx(*sections,get_section_name(sections1,ns.st_shndx,be),be),be)
                                            : read16(get_section_idx(*sections,get_section_name(sections2,ns.st_shndx,be),be),be);
                }
                out.symbols[out.nbSymbols] = ns;
                if(pass==0) sym_mapping1[i] = out.nbSymbols++;
                else sym_mapping2[i] = out.nbSymbols++;
            }
        }
    }


    //FINALISATION : Copie des structures dans les buffers de sections 
    out.size_names=strOff;

    int symtab_idx = get_section_idx(*sections,".symtab",be);
    Elf32_Word symtab_size = out.nbSymbols*sizeof(Elf32_Sym);
    (*sections).headers[symtab_idx].sh_size=read32(symtab_size,be);
    (*sections).content[symtab_idx]=malloc(symtab_size);
    if (!(*sections).content[symtab_idx]){
        perror("echec alloc symtab in merge symbols\n");
        exit(EXIT_FAILURE);
    }
    memcpy((*sections).content[symtab_idx],out.symbols,symtab_size);

    int strtab_idx = read32((*sections).headers[symtab_idx].sh_link,be);
    (*sections).headers[strtab_idx].sh_size=read32(out.size_names,be);
    (*sections).content[strtab_idx]=malloc(out.size_names);
    if (!(*sections).content[strtab_idx]){
        perror("echec alloc symtab in merge symbols\n");
        exit(EXIT_FAILURE);
    }
    memcpy((*sections).content[strtab_idx],out.names,out.size_names);
    
    return out;
}



/*fonction qui renvoie si la table de symboles contient le symbol "main" 
(pour verifier si c'est le fichier qui contient le main ou pas) */
int does_contain_main(SymbolsTable s, int be){
    for (int i=0; i<s.nbSymbols; i++){
        if (ELF32_ST_BIND(s.symbols[i].st_info)!=STB_GLOBAL) continue;
        char* c = s.names+read32(s.symbols[i].st_name, be);
        if (strcmp("main", c)==0) return 1;
    }
    return 0;
}


void free_sym(SymbolsTable *s){
    free(s->names);
    s->names = NULL;
    free(s->symbols);
    s->symbols = NULL;
    s->nbSymbols = 0;
    s->size_names = 0;
}
