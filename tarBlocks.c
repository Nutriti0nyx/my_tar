//?------------------[HEADERS]------------------
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <pwd.h>
#include <grp.h>
#include <errno.h>
#include "header.h"

//?------------------[TYPES]------------------

typedef enum {
    FALSE,
    TRUE
} bool;

//?------------------[BLOCKS]------------------

int fHeader(int file, char * name, int block){
    struct stat st;
    lseek(file, 0+512*block, 0);
    char ** prefix_name = fileFullName(name);
    if (lstat(name,&st)==0){
        char flag = *typeFlagConvert(st.st_mode);
        if (flag == '_'){
            errorHandler(-2, name);
        return -1;
        }
        fileWrite(file, prefix_name[1],-1,100, 1);                                                                                     // name + nulls = 100 | pos : 0
        fileWrite(file, concat(3, 7, "00", base(st.st_mode, 4, 8), " "), 7, 8, 1);                                                     // perms + space + null = 8 | pos : 100
        fileWrite(file, concat(2, 7, base(st.st_uid, 6, 8), " "), 7, 8, 1);                                                            // uid + space + null = 8 | pos : 108
        fileWrite(file, concat(2, 7, base(st.st_gid, 6, 8), " "), 7, 8, 1);                                                            // gid + space + null = 8 | pos : 116
        fileWrite(file, flag == '2' ? "00000000000 " : concat(2, 12, base(st.st_size, 11, 8)," "), 12, 12, flag == '2' ? 0 : 1);       // size + space = 12 | pos : 124
        fileWrite(file, concat(2, 12, base(st.st_mtime, 11, 8), " "), 12, 12, 1);                                                      // mod-time + space = 12 | pos : 136
        fileWrite(file, "        ", 8, 8, 0);                                                                                          // 8 spaces = 8 | pos : 148
        fileWrite(file, &flag, 1, 1, 0);                                                                                               // flag = 1 | pos : 156 
        fileWriteLink(file, name);                                                                                                     // link + nulls = 100 | pos : 157
        fileWrite(file, "ustar\0", 6, 6, 0);                                                                                           // ustar + null = 6 | pos : 257
        fileWrite(file, "00", 2, 2, 0);                                                                                                // 00 | pos : 263
        fileWrite(file, getpwuid(st.st_uid)->pw_name,-1,32, 0);                                                                        // user + nulls = 32 | pos : 265
        fileWrite(file, getgrgid(st.st_gid)->gr_name,-1,32, 0);                                                                        // guest + nulls = 32 | pos : 297 
        fileWrite(file, concat(2, 7, base(minor(st.st_rdev), 6, 8)," "), 7, 8, 1);                                                     // minor + space + null = 8 | pos : 329
        fileWrite(file, concat(2, 7, base(major(st.st_rdev), 6, 8)," "), 7, 8, 1);                                                     // major + space + null = 8 | pos : 337
        fileWrite(file, prefix_name[0], -1, 155, 1);                                                                                   // prefix + nulls = 155 | pos : 345
        fileWrite(file, "\0\0\0\0\0\0\0\0\0\0\0\0", 12, 12, 0);                                                                        // nulls = 12 | pos = 500
        writeChksum(file,block);                                                                                                       // chksum + null + space = 8 | pos = 148
        free(prefix_name);
        return 0;
    } else {
        errorHandler(errno, name);
        return -1;
    }
}

int fContent(int fileArc, char * name, int block){
    int fileSrc = open(name, O_RDONLY);
    if (fileSrc>0){
        int count = 0;
        lseek(fileArc, 512*block, 0);
        struct stat st;
        lstat(name,&st);
        char c;
        if (typeFlagConvert(st.st_mode)[0] != '2'){
            while (read(fileSrc, &c, 1) > 0){
                write(fileArc, &c, 1);
                count++;
            }
        }
        while (count++%512 != 0){
            write(fileArc, "\0",1);
        }
        close(fileSrc);
        return (count-1)/512;
    } else {
        errorHandler(errno, name);
        lseek(fileArc, 512*(block-1), 0);
        fileWrite(fileArc,"",0,512, 0);
        return -1;
    }
}

void voidBlock(int file){
    lseek(file, 0, SEEK_END);
    fileWrite(file,"",0,512, 0);
}

int blockcount(int file){
    lseek(file, 0, 0);
    int count = 0;
    char _[512];
    while(read(file,&_,512)>0){
        count++;
    }
    return count;
}

size_t seekSize(int file, int block){
    int size = 0;
    char * size_c = malloc(11);
    lseek(file, block*512 + 124, 0);
    read(file, size_c, 11);
    for (int i = 10, fact = 1; i>=0; i--, fact *= 8){
        size += (size_c[i]-'0')*fact;
    }
    return size;
}

time_t seekMTime(int file, int block){
    int mTime = 0;
    char * mTime_c = malloc(11);
    lseek(file, block*512 + 136, 0);
    read(file, mTime_c, 11);
    for (int i = 10, fact = 1; i>=0; i--, fact *= 8){
        mTime += (mTime_c[i]-'0')*fact;
    }
    return mTime;
}

int isEnd(int file, int block){
    char c;
    lseek(file, block*512, 0);
    read(file, &c, 1);
    if (c == '\0'){
        lseek(file, (block+1)*512, 0);
        if (read(file, &c, 1)){
            return -1;
        }
        if (c == '\0'){
            return 1;
        }
    }
    return 0;
}

int posInTar(int file, char * name){
    char c = -1;
    int i;
    bool similar;
    int errTar;
    for (int block = 0; !(errTar = isEnd(file, block)); block++){
        if (errTar<0){
            return -2;
        }
        i = 0;
        similar = TRUE;
        lseek(file, block*512 + 345, 0);
        read(file, &c, 1);
        while (c != '\0' && name[i] != '\0'){ 
            if (c != name[i++]){
                similar = FALSE;
            }
            read(file, &c, 1);
        }
        lseek(file, block*512,0);
        read(file, &c, 1);
        while (i < 100 && c != '\0' && name[i] != '\0'){
            if (c != name[i++]){
                similar = FALSE;
            }
            read(file, &c, 1);
        }
        if (similar && name[i] == '\0' && c == '\0'){
            return block;
        }
    }
    return -1;
}