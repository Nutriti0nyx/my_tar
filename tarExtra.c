#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <utime.h>
#include <errno.h>
#include <sys/stat.h>
#include "header.h"

int chksum(int file, int block){
    char * chk = malloc(8);
    char * sum = malloc(512);
    lseek(file, 148+block*512, 0);
    read(file, chk, 8);
    lseek(file, block*512, 0);
    read(file, sum, 512);
    int totalValue = total(sum, 512) - total(chk, 8) + 256;
    return totalValue == rbase(chk, 6, 8);
}

void setModTimeFromTar(int fileArc, int block, char * name){
    char * modTime = malloc(11);
    lseek(fileArc, 136 + block*512, 0);
    read(fileArc, modTime, 11);
    struct utimbuf filetime;
    filetime.modtime = rbase(modTime, 11, 8);
    utime(name, &filetime);
    free(modTime);
}

int fileFillContentFromTar(int fileArc, int file, int block, int size){
    char * content = malloc(513);
    lseek(fileArc, ++block*512, 0);
        for (int i = 0; i*512<size; i++){
            read(fileArc, content, 512);
            content[512] = 0;
            fileWrite(file, content, -1, -1);
            block++;
    }
    free(content);
    return block;
}

int getSizeFromTar(int file, int block){
    char * size = malloc(11);
    int sizeInt;
    lseek(file, 124 + block*512, 0);
    read(file, size, 11);
    sizeInt = rbase(size, 11, 8);
    free(size);
    return sizeInt;
}

char * getNameFromTar(int file, int block){
    char * name = malloc(255);
    lseek(file, 345 + block*512,0);
    read(file, name, 155);
    lseek(file, block*512, 0);
    read(file, &name[155], 100);
    return removeNull(name, 255);
}

int getPermsFromTar(int file, int block){
    char * perms = malloc(6);
    lseek(file, 100 + block*512, 0);
    read(file, perms, 6);
    int permsInt = rbase(perms, 6, 8);
    return permsInt;
}

char * getSymLinkFromTar(int file, int block){
    char * slink = malloc(100);
    lseek(file, 157 + block*512, 0);
    read(file, slink, 100);
    return removeNull(slink, 100);
}

int fileCreateFromTar(int fileArc, int block){
    if (chksum(fileArc, block)){
        char * name = getNameFromTar(fileArc, block);
        int perms = getPermsFromTar(fileArc, block);
        int file = open(name, O_CREAT | O_WRONLY | O_APPEND | O_TRUNC, 0777);
        chmod(name, perms);
        if (file == -1){
            errorHandler(errno, name);
        } 
        int size = getSizeFromTar(fileArc, block);
        block = fileFillContentFromTar(fileArc, file, block, size);
        close(file);
        setModTimeFromTar(fileArc, block, name);
        free(name);
    } else {
        errorHandler(-1, "");
    }
    return block;
}

int dirCreateFromTar(int fileArc, int block){
    if (chksum(fileArc, block)){
        char * name = getNameFromTar(fileArc, block);
        int perms = getPermsFromTar(fileArc, block);
        if (mkdir(name, perms) == -1){
            if (errno == 17){
                chmod(name, perms);
                errno = 0;
            } else {
                errorHandler(errno, name);
            }
        }
        setModTimeFromTar(fileArc, block, name);
        free(name);
    } else {
        errorHandler(-1, "");
        return block;
    }
    return block + 1;
}
#include <stdio.h>
int symLinkCreateFromTar(int fileArc, int block){ 
    if (chksum(fileArc, block)){
        char * name = getNameFromTar(fileArc, block);
        char * slink = getSymLinkFromTar(fileArc, block);
        if (symlink(slink, name) == -1) { //! slink : dossier sur lequel ça pointe
            printf("%d", errno);
            errorHandler(errno, name);
        }
        setModTimeFromTar(fileArc, block, name);
        free(name);
    } else {
        errorHandler(-1, "");
        return block;
    }
    return block + 1;
}

int fifoCreateFromTar(int fileArc, int block){
    if (chksum(fileArc, block)){
        char * name = getNameFromTar(fileArc, block);
        int perms = getPermsFromTar(fileArc, block);
        if (mkfifo(name, perms) == -1){
            errorHandler(errno, name);
        }
        setModTimeFromTar(fileArc, block, name);
        free(name);
    } else {
        errorHandler(-1, "");
        return block;
    }
    return block + 1;
}

        // fileWrite(file, prefix_name[1],-1,100);                                                                                     //* name + nulls = 100 | pos : 0
        // fileWrite(file, concat(3, 7, "00", base(st.st_mode, 4, 8), " "), 7, 8);                                                     //* perms + null = 8 | pos : 100
        // fileWrite(file, concat(2, 7, base(st.st_uid, 6, 8), " "), 7, 8);                                                            //! uid + space + null = 8 | pos : 108
        // fileWrite(file, concat(2, 7, base(st.st_gid, 6, 8), " "), 7, 8);                                                            //! gid + space + null = 8 | pos : 116
        // fileWrite(file, *typeFlagConvert(st.st_mode) == '2' ? "00000000000 " : concat(2, 12, base(st.st_size, 11, 8)," "),12,12);   //* size + space = 12 | pos : 124
        // fileWrite(file, concat(2, 12, base(st.st_mtime, 11, 8), " "), 12, 12);                                                      //* mod-time + space = 12 | pos : 136
        // fileWrite(file, "        ", 8, 8);                                                                                          //* 8 spaces = 8 | pos : 148
        // fileWrite(file, typeFlagConvert(st.st_mode),1,1);                                                                           //? flag = 1 | pos : 156 
        // fileWriteLink(file, name);                                                                                                  //? link + nulls = 100 | pos : 157
        // fileWrite(file, "ustar\0", 6, 6);                                                                                           //* ustar + null = 6 | pos : 257
        // fileWrite(file, "00", 2, 2);                                                                                                //* 00 | pos : 263
        // fileWrite(file, getpwuid(st.st_uid)->pw_name,-1,32);                                                                        //! user + nulls = 32 | pos : 265
        // fileWrite(file, getgrgid(st.st_gid)->gr_name,-1,32);                                                                        //! guest + nulls = 32 | pos : 297 
        // fileWrite(file, concat(2, 7, base(minor(st.st_rdev),6,8)," "),7,8);                                                         //? minor + space + null = 8 | pos : 329
        // fileWrite(file, concat(2, 7, base(major(st.st_rdev),6,8)," "),7,8);                                                         //? major + space + null = 8 | pos : 337
        // fileWrite(file, prefix_name[0],-1,155);                                                                                     //* prefix + nulls = 155 | pos : 345
        // fileWrite(file, "\0\0\0\0\0\0\0\0\0\0\0\0", 12, 12);                                                                        //* nulls = 12 | pos = 500
        // writeChksum(file,block);                                                                                                    //* chksum + null + space = 8 | pos = 148

