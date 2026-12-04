#include <unistd.h>
#include <errno.h>

void fileNameErr(char * name){
    for (int i = 0; name[i]; i++){
        write(2, &name[i], 1);
    }
}

void damagedTarErr(){
    write(2, "my_tar: Damaged tar archive", 27);
}

void unsupportedFileErr(char * name){
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Unsupported file type\n", 24);
}

void fileNotFoundErr(char * name){ 
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Cannot stat: No such file or directory\n", 41);
    errno = 0;
}

void fileAccesDeniedErr(char * name){ 
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Cannot open: Permission denied\n", 33);
    errno = 0;
}

void openLimitProcErr(char * name){ //? Supposed to
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Cannot open: Too many open files\n", 35);
    errno = 0;
}

void openLimitSysErr(char * name){ //? Supposed to
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Cannot open: Too many open files in system\n", 45);
    errno = 0;
}

void writeLimitErr(char * name){ //? Supposed to
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Cannot write: No space left on device\n", 41);
    errno = 0;
}

void symLinkExceedErr(char * name){
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Cannot open: Too many levels of symbolic links\n", 49);
    errno = 0;
}

void nameErr(char * name){ 
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Cannot open: Invalid name format\n", 34);
    errno = 0;
}

void unknownErr(char * name){
    write(2, "my_tar: ", 8);
    fileNameErr(name);
    write(2, ": Unknown Error\n", 16);
    errno = 0;
}

void errorHandler(int error, char * target, ...){
    if (error == -2){
        unsupportedFileErr(target); 
    } else if (error == -1){
        damagedTarErr();
    } else if (error == 2){
        fileNotFoundErr(target);
    } else if (error == 13){
        fileAccesDeniedErr(target);
    } else if (error == 23){
        openLimitProcErr(target);
    } else if (error == 24){
        openLimitSysErr(target);
    } else if (error == 28){
        writeLimitErr(target);
    } else if (error == 62){
        symLinkExceedErr(target);
    } else if (error == 92){
        nameErr(target);
    } else {
        unknownErr(target);
    }
}

