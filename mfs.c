/**************************************************************
* Class:  CSC-415-03 Fall 2023
* Names: Alexander Scott Griffin, Noah Hai, Naw San, Luis Alvarado Rivas
* Student IDs:916295762, 922492620, 922923089, 920763269
* GitHub Name: csc415-filesystem-Naw-San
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
char currentWorkingDir[PATH_MAX]="/";

//ls / and . fails:bug

// fs_setcwd 
int fs_setcwd(char *pathname) {
	if (fs_isDir(pathname)) {
		if(pathname[0]!='/'){
			pathname=strcat(currentWorkingDir,pathname);
		}
		strncpy(currentWorkingDir,pathname, PATH_MAX);
		currentWorkingDir[PATH_MAX - 1] = '\0'; // Ensure null termination

		ppInfo* dirInfo=malloc(sizeof(ppInfo));
		int infoStatus=ParsePath(pathname,dirInfo);
		if(dirInfo->index==-1){
			printf("last");
			exit(EXIT_FAILURE);
		}
		DirectoryEntry* dir =LoadDir(&(dirInfo->parent[dirInfo->index]));
		if(dir==NULL){
				printf("\nNull dir\n");
				return -3;
		}
		cwd=dir;
		free(dirInfo);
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
	ppInfo* info=malloc(sizeof(ppInfo));
	int infostatus = ParsePath((char*)path,info);

	if (info->index == -1) {
		printf("Error: Path does not exist\n");
		return -1;
	}
	buf->st_size = info->parent[info->index].Size;
	buf->st_accesstime = info->parent[info->index].accessed;
	buf->st_modtime = info->parent[info->index].modified;
	buf->st_createtime = info->parent[info->index].creation_time;
	buf->st_blksize = vcb->block_size; // Use block size from VCB
	buf->st_blocks = (info->parent[info->index].Size + buf->st_blksize - 1) / buf->st_blksize; // Calculate block counts
	free(info);
	return 0;
}
