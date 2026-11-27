#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include "header.h"

int chksum(int file, int block){
    char * chk = malloc(8);
    //char * sum = malloc(512);
    lseek(file, 0, 0);
    read(file, chk, 8);
    // lseek(file, block*512, 0);
    // read(file, sum, 512);
    int totalValue = total(chk, 8);
    //int totalValue = total(sum, 512) - total(chk, 8) + 256;
    //printf("%d, %d", totalValue,rbase(chk, 8, 8));
    return 0;
    return totalValue == rbase(chk, 8, 8);
}

int fileCreate(int fileArc, int block){
    char * name = malloc(255);
    lseek(fileArc, 345 + block*512,0);
    read(fileArc, name, 155);
    lseek(fileArc, block*512, 0);
    read(fileArc, &name[156], 100);
    int file = open(removeNull(name, 255), O_CREAT, 777); //TODO : Free 2 mallocs
    //lseek(fileArc,block*512,0);
    chksum(file, block);
    //printf("%d", chksum(file, block));
    return 0;
}

int main(){
    int f = open("arc.tar", O_RDONLY);
    fileCreate(f,0);
    close(f);
}