#include<stdio.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<sys/mman.h>
#include<fcntl.h>
#include<unistd.h>
#include<string.h>
#include<stdlib.h>

#define PIPE_WRITE_NAME "RESP_PIPE_57874"
#define PIPE_READ_NAME "REQ_PIPE_57874"

void writeString(int fd, char *s)
{
	for(int i=0; i<strlen(s); i++)
	{
		write(fd, s+i, sizeof(char));
	}
	char c='#';
	write(fd, &c, sizeof(char));
}
int multiple(int x)
{
	int i=0;
	while(i<x)
	{
		i+=1024;
	}
	return i;
}
int main()
{
	if(0!=mkfifo(PIPE_WRITE_NAME, 0600))
	{
		perror("Err creating FIFO");
		return 1;
	}
	int fd_read=-1;
	fd_read=open(PIPE_READ_NAME, O_RDONLY);
	if(-1==fd_read)
	{
		perror("Could not open FIFO");
		return 1;
	}
	int fd_write=-1;
	fd_write=open(PIPE_WRITE_NAME, O_WRONLY);
	if(-1==fd_write)
	{
		perror("Could not open FIFO");
		return 1;
	}
	char start[]="START";
	writeString(fd_write, start);

	char input[1000];
	int l=0;
	volatile char *sharedChar=NULL;
	volatile char *sharedChar2=NULL;
	int shmFd=-1, fd=-1, filesize=0;
	unsigned int size;
	while(1==read(fd_read, input+l, sizeof(char)))
	{
		if('#'==input[l])
		{
			input[l]=0;
			if(0==strcmp(input, "PING"))
			{
				char s1[]="PING";
				writeString(fd_write, s1);
				char s2[]="PONG";
				writeString(fd_write, s2);
				unsigned int x=57874;
				write(fd_write, &x, sizeof(x));
			}
			if(0==strcmp(input, "CREATE_SHM"))
			{
				char s1[]="CREATE_SHM";
				char s2[]="SUCCESS";
				char s3[]="ERROR";
				read(fd_read, &size, sizeof(size));
				shmFd=shm_open("/gBxBNP", O_CREAT | O_RDWR, 0644);
				if(shmFd<0)
				{
					writeString(fd_write, s1);
					writeString(fd_write, s3);
				}
				else
				{
					if(-1==ftruncate(shmFd, size))
					{
						writeString(fd_write, s1);
						writeString(fd_write, s3);
					}
					else
					{
						sharedChar=(volatile char*)mmap(0, size, PROT_READ | PROT_WRITE, MAP_SHARED, shmFd, 0);
						if((void*)-1==sharedChar)
						{
							writeString(fd_write, s1);
							writeString(fd_write, s3);
						}
						else
						{
							writeString(fd_write, s1);
							writeString(fd_write, s2);
						}
					}
				}
			}
			if(0==strcmp(input, "WRITE_TO_SHM"))
			{
				unsigned int offset, value;
				char s1[]="WRITE_TO_SHM";
				char s2[]="SUCCESS";
				char s3[]="ERROR";

				read(fd_read, &offset, sizeof(offset));
				read(fd_read, &value, sizeof(value));

				if(offset<0 || offset>size-4)
				{
					writeString(fd_write, s1);
					writeString(fd_write, s3);
				}
				else
				{
					lseek(shmFd, offset, SEEK_SET);
					write(shmFd, &value, sizeof(value));
					writeString(fd_write, s1);
					writeString(fd_write, s2);
				}
			}
			if(0==strcmp(input, "MAP_FILE"))
			{
				char s1[]="MAP_FILE";
				char s2[]="SUCCESS";
				char s3[]="ERROR";
				int j=0;
				char fileName[255];
				read(fd_read, fileName+j, sizeof(char));
				while('#'!=fileName[j])
				{
					j++;
					read(fd_read, fileName+j, sizeof(char));
				}
				fileName[j]=0;
				fd=open(fileName, O_RDONLY);
				if(0>fd)
				{
					writeString(fd_write, s1);
					writeString(fd_write, s3);
				}
				else
				{
					struct stat statbuf;
					fstat(fd, &statbuf);
					filesize=statbuf.st_size;

					sharedChar2=(volatile char*)mmap(0, filesize, PROT_READ, MAP_SHARED, fd, 0);
					if(sharedChar2==(void*)-1)
					{
						writeString(fd_write, s1);
						writeString(fd_write, s3);
					}
					else
					{
						writeString(fd_write, s1);
						writeString(fd_write, s2);
					}
				}
			}
			if(0==strcmp(input, "READ_FROM_FILE_OFFSET"))
			{
				char s1[]="READ_FROM_FILE_OFFSET";
				char s2[]="SUCCESS";
				char s3[]="ERROR";

				unsigned int offset, no_of_bytes;
				read(fd_read, &offset, sizeof(offset));
				read(fd_read, &no_of_bytes, sizeof(no_of_bytes));

				if(offset+no_of_bytes>filesize)
				{
					writeString(fd_write, s1);
					writeString(fd_write, s3);
				}
				else
				{
					for(int i=0; i<no_of_bytes; i++)
					{
						sharedChar[i]=sharedChar2[i+offset];
					}
					writeString(fd_write, s1);
					writeString(fd_write, s2);
				}
			}
			if(0==strcmp(input, "READ_FROM_FILE_SECTION"))
			{
				char s1[]="READ_FROM_FILE_SECTION";
				char s2[]="SUCCESS";
				char s3[]="ERROR";

				unsigned int section_no, offset, no_of_bytes;
				read(fd_read, &section_no, sizeof(section_no));
				read(fd_read, &offset, sizeof(offset));
				read(fd_read, &no_of_bytes, sizeof(no_of_bytes));

				int i=4;//magic
				i+=2;//size
				i+=1;//version
				i++;//no_of_sections
				int k=1;
				while(k!=section_no)
				{
					i+=16;//name
					i+=2;//type
					i+=8;//offset and size
					k++;
				}
				i+=18;//name and type
				unsigned int sec_offset=*(unsigned int*)(sharedChar2+i);
				i+=4;
				unsigned int sec_size=*(unsigned int*)(sharedChar2+i);

				i=sec_offset;
				if(offset+no_of_bytes>sec_size || (void*)-1==sharedChar2 || (void*)-1==sharedChar || sec_offset+no_of_bytes>filesize)
				{
					writeString(fd_write, s1);
					writeString(fd_write, s3);
				}
				else
				{
					for(int h=0; h<no_of_bytes; h++)
					{
						sharedChar[h]=sharedChar2[i+offset+h];
					}
					writeString(fd_write, s1);
					writeString(fd_write, s2);
				}
			}
			if(0==strcmp(input, "READ_FROM_LOGICAL_SPACE_OFFSET"))
			{
				char s1[]="READ_FROM_LOGICAL_SPACE_OFFSET";
				char s2[]="SUCCESS";
				char s3[]="ERROR";

				unsigned int logical_offset, no_of_bytes;
				read(fd_read, &logical_offset, sizeof(logical_offset));
				read(fd_read, &no_of_bytes, sizeof(no_of_bytes));
				int section_contor=1;
				int i=4;//magic
				i+=2;//size
				i+=1;//version
				int no_of_sections=sharedChar2[i++];//no_of_sections
				int r=0;
				while(1)
				{
					if(section_contor>no_of_sections)
					{
						writeString(fd_write, s1);
						writeString(fd_write, s3);
						break;
					}
					i+=18;//name and type
					unsigned int sec_offset=*(unsigned int*)(sharedChar2+i);
					i+=4;
					unsigned int sec_size=*(unsigned int*)(sharedChar2+i);
					i+=4;
					if(multiple(r+sec_size)>=logical_offset+no_of_bytes)
					{
						int real_offset=logical_offset-r;
						for(int o=0; o<no_of_bytes; o++)
						{
							sharedChar[o]=sharedChar2[o+real_offset+sec_offset];
						}	
						writeString(fd_write, s1);
						writeString(fd_write, s2);
						break;
					}
					r+=sec_size;
					r=multiple(r);
					section_contor++;
				}
			}
			if(0==strcmp(input, "EXIT"))
			{
				break;
			}
			l=0;
		}
		else
		{
			l++;
		}
	}
	close(fd_write);
	close(fd_read);
	unlink(PIPE_WRITE_NAME);
	return 0;
}