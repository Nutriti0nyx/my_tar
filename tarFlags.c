//?------------------[HEADERS]------------------

#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

//?------------------[TYPES]------------------

typedef enum {
    FALSE,
    TRUE
} bool;

//?------------------[BLOCKS]------------------

void fHeader(int file, char * name, int block);

int fContent(int fileArc, char * name, int block);

int blockcount(int file);

bool isEnd(int file, int block);

size_t seekSize(int file, int block);

time_t seekMTime(int file, int block);

int posInTar(int file, char * name);

void voidBlock(int file);

//?------------------[FLAGS]------------------

void createTar(char * arc, char ** names, int l){
    int file = open(arc, O_RDWR | O_CREAT | O_TRUNC, 0777);
    int block = 0;
    for (int i = 0; i<l;i++){
        fHeader(file,names[i],block++);
        block += fContent(file, names[i], block);
    }
    voidBlock(file);
    close(file);
}

void appendTar(char * arc, char ** names, int l){
    int file = open(arc, O_RDWR);
    int block = blockcount(file)-2;
    for (int i = 0; i<l; i++){
        fHeader(file,names[i],block++);
        block += fContent(file, names[i], block);
    }
    voidBlock(file);
    close(file); 
}

void addIfNewTar(char * arc, char ** names, int l){
    int file = open(arc, O_RDWR);
    int block;
    struct stat st;
    for (int i = 0; i<l; i++){
        if ((block = posInTar(file, names[i])) < 0){
            block = blockcount(file)-2; 
            fHeader(file, names[i], block++);
            fContent(file, names[i], block);
            voidBlock(file);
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
}

void listTar(char * arc){
    int file = open(arc, O_RDONLY);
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
}