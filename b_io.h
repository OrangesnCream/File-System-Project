/**************************************************************
* Class:  CSC-415-03 Fall 2023
* Names: Alexander Scott Griffin, Noah Hai, Naw San, Luis Alvarado Rivas
* Student IDs:916295762, 922492620, 922923089, 920763269
* GitHub Name: csc415-filesystem-Naw-San
* Group Name: Plaid
* Project: Basic File System
*
* File: b_io.h
*
* Description: Interface of basic I/O functions
*
**************************************************************/

#ifndef _B_IO_H
#define _B_IO_H
#include <fcntl.h>
#include "mfs.h"
#include "fsLow.h"

typedef int b_io_fd;

b_io_fd b_open (char * filename, int flags);
int b_read (b_io_fd fd, char * buffer, int count);
int b_write (b_io_fd fd, char * buffer, int count);
int b_seek (b_io_fd fd, off_t offset, int whence);
int b_close (b_io_fd fd);
int getLocation(int fd);
int freeSpace(int fd);
int getFilePointer(int fd);
int findEndOfFile(DirectoryEntry* file,char *path);
DirectoryEntry*  GetFileInfo(char* filename);
DirectoryEntry*  GetParentInfo(char* filename);

#endif

