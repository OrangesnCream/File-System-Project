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
//char currentWorkingDir[PATH_MAX] = "/";
extern VCB myVCB;


// Function to check if a path is a directory - need implementation!
int fs_isDir(const char *pathname) {

	return 1;
}

DirectoryEntry* findDirectoryEntry(const char *pathname) {
    // First, we need to load the root directory from disk.
    // The root directory's location is stored in the VCB.
    DirectoryEntry* rootDir = malloc(myVCB.block_size);
    if (rootDir == NULL) {
        perror("Error allocating memory for root directory");
        return NULL;
    }

    if (LBAread(rootDir, 1, myVCB.root_dir_block) == -1) {
        printf("Error reading root directory from disk\n");
        free(rootDir);
        return NULL;
    }

    // Now we need to iterate over the entries in the root directory.
    int numEntries = myVCB.block_size / sizeof(DirectoryEntry);
    for (int i = 0; i < numEntries; i++) {
        if (strcmp(rootDir[i].name, pathname) == 0) {

            return &rootDir[i];
        }
    }

    // If we get here, the entry was not found in the root directory.
    free(rootDir);
    return NULL;
}

// fs_setcwd 
int fs_setcwd(char *pathname) {
	if (fs_isDir(pathname)) {
		strncpy(currentWorkingDir, pathname, PATH_MAX);
		currentWorkingDir[PATH_MAX - 1] = '\0'; // Ensure null termination
		retrun 0;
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
	buf->st_blksize = myVCB.block_size; // Use block size from VCB
	buf->st_blocks = (entry->Size + buf->st_blksize - 1) / buf->st_blksize; // Calculate block counts

	return 0;
}
