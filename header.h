//?------------------[HEADERS]------------------

#include <sys/types.h>

//?------------------[FLAGS]------------------

void createTar(char * arc, char ** names, int l);

void appendTar(char * arc, char ** names, int l);

void listTar(char * arc);

void addIfNewTar(char * arc, char ** names, int l);

void extractTar(char * name);

//?------------------[ERRORS]------------------

void errorHandler(int error, char * target, ...);

//?------------------[WRITER]------------------

void fileWrite(int file, char* str, int strl, int l, int f);

void fileWriteLink(int file, char * name);

void writeChksum(int file, int block);

//?------------------[BLOCKS]------------------

int fHeader(int file, char * name, int block);

int fContent(int fileArc, char * name, int block);

int blockcount(int file);

int isEnd(int file, int block);

size_t seekSize(int file, int block);

time_t seekMTime(int file, int block);

int posInTar(int file, char * name);

void voidBlock(int file);

//?------------------[EXTRA]------------------

char * getNameFromTar(int file, int block);

int chksum(int file, int block);

int fileCreateFromTar(int fileArc, int block);

int dirCreateFromTar(int fileArc, int block);

int symLinkCreateFromTar(int fileArc, int block);

int fifoCreateFromTar(int fileArc, int block);

//?------------------[TOOLS]------------------

char * concat(int n, int l, ...);

char ** fileFullName(char * fullName);

char * typeFlagConvert(int type);

char * base(int n, int l, int base);

int rbase(char * str, int l, int base);

char * removeNull(char * str, int l);

int total(char * str, int l);