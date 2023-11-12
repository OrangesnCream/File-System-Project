/**************************************************************
* Class:  CSC-415-0# Fall 2021
* Names:
* Student IDs:
* GitHub Name:
* Group Name:
* Project: Basic File System
*
* File: mkdir.c
*
* Description: Makedirectory and type check methods
*
**************************************************************/

#include "mfs.h"
#include "fsLow.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
//don't change this file without warning ahead of time on discord

//fs_isFile
//fs_isDir
//fs_mkdir
int fs_isFile(char * filename){
    return -1;
}	//return 1 if file, 0 otherwise
int fs_isDir(char * pathname){
    return -1;
}	//return 1 if directory, 0 otherwise
int fs_mkDir(char * pathname, mode_t mode){
    return -1;
}
int ParsePath(char* path,ppInfo* ppi){
    if (path == NULL)
		return(-1);
	if (ppi == NULL)
		return(-1);
	DirectoryEntry* startdir;
    if(path[0]=='/'){
        startdir=
    }

}