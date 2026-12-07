# MY_TAR
***

## Task
Le projet consiste en une commande faisant office de gestionnaire d'archive intégral pour le format .tar, au format ustar.

## Description
Le programme, une fois compilé et appelé, surveille la présence de flags pour déterminer le type d'opération et l'archive en jeu. Lors d'une création d'archive, il extrait avec lstat les informations de chaque fichier concerné et crée une en-tête de 512 octets. Il écrit ensuite le contenu par blocs de 512.
Pour l'extraction, chaque fichier est recréé à partir des informations stockées dans les en-tête, puis écrit leur contenu dans le fichier.

## Installation
Un Makefile est chargé de compiler l'ensemble des programmes : 
- my_tar.c contient le main() et repère les flags
- tarFlags.c contient les fonctions de traitement par flags
- tarBlock.c contient les fonctions en charge de lancer l'écriture de chaque block de 512 dans les archives
- tarWriter.c contient les fonctions écrivant du contenu dans des fichiers
- tarExtra.c contient les fonctions visant extraire des fichiers d'une archive
- tarErrorWriter.c contient les fonctions de gestion des erreurs
- tarTool.c contient des fonctions spécifiques telle que celles de gestion de chaînes de caractères
- header.h n'est pas compilé. Il sert à référencer les fonctions utilisés par les programmes entre eux.
- my_tar est l'exécutable compilé.

## Usage
La fonction d'exécute de la manière suivante : 
> ./my_tar [-f archive] [-c/r/u/t/x] fichier1 fichier2...
- -f précède l'archive visée par la commande. Il est en théorie obligatoire
- -c crée une archive du nom fourni. Si elle existe déjà, celle-ci est écrasée
- -r ajoute les fichiers fournis à une archive déjà existante
- -u ajoute les fichiers fournis à une archive déjà existante si ceux-ci n'y figurent pas ou présentent dans l'archive une date de modification antérieure
- -t liste le nom des fichiers d'une archive
- -x extrait les fichiers d'une archive

