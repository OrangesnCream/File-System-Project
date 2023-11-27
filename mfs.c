/**************************************************************
* Class:  CSC-415-0# Fall 2021
* Names: Naw San
* Student IDs: 922923089
* GitHub Name: Naw-San
* Group Name: Plaid
* Project: Basic File System
*
* File: mfs.c
*
* Description: Main driver for file system assignment.
*
* This file is where you will start and initialize your system
*
**************************************************************/

#include "mfs.h"
#include "fsLow.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// Global variable to store the current working directory path


// fs_setcwd 
int fs_setcwd(char *pathname) {
	if (fs_isDir(pathname)) {
		ppInfo* dirInfo=malloc(sizeof(ppInfo));
    int infoStatus=ParsePath(pathname,dirInfo);
    if(dirInfo->index==-1){
        exit(EXIT_FAILURE);
    }
    DirectoryEntry* dir =LoadDir(&(dirInfo->parent[dirInfo->index]));
    if(dir==NULL){
            return -3;
    }
	cwd=&dir[0];
		strncpy(currentWorkingDir, pathname, PATH_MAX);
		currentWorkingDir[PATH_MAX - 1] = '\0'; // Ensure null termination
		return 0;
	}else {
		printf("Error: Path is not a directory\n");
		return -1;
	}
}

// fs_getcwd
char *fs_getcwd(char *buf, size_t size) {
	if (strlen(currentWorkingDir) + 1 > size) {
		printf("Error: Buffer size is too small for the current working directory.\n");
		return NULL;
	}
	return strncpy(buf, currentWorkingDir, size);
}

// fs_stat
int fs_stat(const char *path, struct fs_stat *buf) {
	DirectoryEntry *entry = findDirectoryEntry(path);
	if (entry == NULL) {
		printf("Error: Path does not exit\n");
		return -1;
	}
	buf->st_size = entry->Size;
	buf->st_accesstime = entry->accessed;
	buf->st_modtime = entry->modified;
	buf->st_createtime = entry->creation_time;
	buf->st_blksize = vcb->block_size; // Use block size from VCB
	buf->st_blocks = (entry->Size + buf->st_blksize - 1) / buf->st_blksize; // Calculate block counts

	return 0;
}
