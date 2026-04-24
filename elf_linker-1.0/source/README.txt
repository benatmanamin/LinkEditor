
pour compiler le fichier de fusionnage
gcc write_elf.c aff*.c mer*.c Utils.c -o write

pour compilerle fichier de lecture :
gcc read.c aff*.c Utils.c -o read



pour compiler des fichiers pour les tester :
arm-none-eabi-gcc -mno-thumb-interwork -c -o  fichier.o fichier.c



pour compiler un fichier .o elf32 :
arm-linux-gnueabi-gcc -static -o fichier fichier.o

pour l'executer :(vous aurez besoin de l'outil qemu)
qemu-arm ./fichier


pour executer read :
comme la commande readelf

pour executer write_elf:
./fichier fichier1.o fichier2.o ...(fichiers .o à fusionner) fichier_out.o

