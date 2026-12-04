//?------------------[HEADERS]------------------

#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include "header.h"

//?------------------[TYPES]------------------

typedef enum {
    FALSE,
    TRUE
} bool;


//?------------------[FLAGS]------------------

void createTar(char * arc, char ** names, int l){
    int file = open(arc, O_RDWR | O_CREAT | O_TRUNC, 0777);
    int error = 0;
    if (file > 0){
        int block = 0;
        for (int i = 0; i<l;i++){
            if (fHeader(file,names[i],block++) == 0){
                block += (error = fContent(file, names[i], block));
            } else {
                block--;
            }
        }
        if (error<0){
            voidBlock(file);
        } else {
            voidBlock(file);
            voidBlock(file);
        }
        close(file);
    } else {
        errorHandler(errno, arc);
    }
}

void appendTar(char * arc, char ** names, int l){
    int file = open(arc, O_RDWR);
    char c;
    if (file > 0){
        int block = blockcount(file)-2;
        for (int i = 0; i<l; i++){
            fHeader(file,names[i],block++);
            block += fContent(file, names[i], block);
        }
        lseek(file, -1024, SEEK_END);
        read(file, &c, 1);
        if (c != '\0'){
            voidBlock(file);
        }
        lseek(file, -512, SEEK_END);
        read(file, &c, 1);
        if (c != '\0'){
            voidBlock(file);
        }
    } else {
        errorHandler(errno, arc);
    }
    close(file); 
}

void addIfNewTar(char * arc, char ** names, int l){
    int file = open(arc, O_RDWR);
    if (file > 0){
        int block;
        struct stat st;
        char c;
        for (int i = 0; i<l; i++){
            if ((block = posInTar(file, names[i])) < 0){
                if (block == -2){
                    errorHandler(errno, arc);
                }
                block = blockcount(file)-2; 
                fHeader(file, names[i], block++);
                fContent(file, names[i], block);       
                lseek(file, -1024, SEEK_END);
                read(file, &c, 1);
                if (c != '\0'){
                    voidBlock(file);
                }
                lseek(file, -512, SEEK_END);
                read(file, &c, 1);
                if (c != '\0'){
                    voidBlock(file);
                }
            } else {
                stat(names[i], &st);
                if (st.st_mtime > seekMTime(file,block)){
                    if (st.st_size/512 == seekSize(file,block)/512){
                        fHeader(file,names[i],block++);
                        fContent(file, names[i], block);
                    }
                }
            }
        } 
    } else {
        errorHandler(errno, arc);
    }
}

void listTar(char * arc){
    int file = open(arc, O_RDONLY);
    if (file > 0){
        int nameLenght = 0;
        char c = -1;
        int block = 0;
        while (!isEnd(file, block)){
            lseek(file, block*512 + 345, 0);
            while (c != '\0'){
                read(file, &c, 1);
                write(1, &c, 1);
            }
            c = -1;
            lseek(file, block*512, 0);
            while (nameLenght++ < 100 && c != '\0'){
                read(file, &c, 1);
                write(1, &c, 1);
            }
            c = -1;
            nameLenght = 0;
            block += 2+seekSize(file, block)/512;
            write(1, "\n", 1);
        }
        close(file);
    } else {
        errorHandler(errno, arc);
    }
}



void extractTar(char * name){
    int file = open(name, O_RDONLY);
    int block = 0;
    int prevBlock = -1;
    char type;
    while (!isEnd(file,block) && prevBlock != block){
        lseek(file, 156 + block*512, 0);
        read(file, &type, 1);
        prevBlock = block;
        if (type == '0'){
            block = fileCreateFromTar(file,block);
        } else if (type == '5'){
            block = dirCreateFromTar(file, block);
        } else if (type == '2'){
            block = symLinkCreateFromTar(file, block);
        } else if (type == '6'){
            block = fifoCreateFromTar(file, block);
        } else {
            if (chksum(file, block)){
                char * fname = getNameFromTar(file, block);
                errorHandler(-2, fname);
                char * size = malloc(12);
                lseek(file, 124 + block*512,0);
                read(file, size, 11);
                size[11] = 0;
            int sizeInt = rbase(size, 11, 8);
            block += sizeInt/512 + 1 + (sizeInt%512 == 0 ? 0 : 1);
            free(size);
            } else {
                errorHandler(-1, "");
            }

        }
    }
    close(file);
}