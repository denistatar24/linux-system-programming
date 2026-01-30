#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>


typedef struct
{
	char name[17];
	short type;
	int offset, size;
}section;

void showVariant()
{
	printf("57874\n");
}
void listDir(char *path, int rec, char *sizeFilter, char *permissionFilter, int *found)
{
    DIR *dir=NULL;
    struct dirent *entry=NULL;
    struct stat statbuf;
    char entryPath[1024];
    if((dir=opendir(path))==NULL)
	{
		perror("ERROR\ninvalid directory path\n");
		exit(1);
	}
	if(0==*found)
    {
        printf("SUCCESS\n");
        *found=1;
    }
    while((entry=readdir(dir))!=NULL)
    {
        if(strcmp(entry->d_name, ".") && strcmp(entry->d_name, ".."))
        {
            snprintf(entryPath, sizeof(entryPath), "%s/%s", path, entry->d_name);
			stat(entryPath, &statbuf);
			if(1==rec && S_ISDIR(statbuf.st_mode))
            {
                listDir(entryPath, rec, sizeFilter, permissionFilter, found);
            }
            if((0<strlen(sizeFilter) && S_ISDIR(statbuf.st_mode)) ||  (0<strlen(sizeFilter) && 0==S_ISDIR(statbuf.st_mode) && statbuf.st_size >= atoi(sizeFilter)))
            {
                continue;
            }
            if(0<strlen(permissionFilter))
            {
                if(('r'==permissionFilter[0] && !(statbuf.st_mode & S_IRUSR)) || ('-'==permissionFilter[0] && (statbuf.st_mode & S_IRUSR)))
				{
					continue;
				}
				if(('w'==permissionFilter[1] && !(statbuf.st_mode & S_IWUSR)) || ('-'==permissionFilter[1]&& (statbuf.st_mode & S_IWUSR)))
				{
					continue;
				}
				if(('x'==permissionFilter[2] && !(statbuf.st_mode & S_IXUSR)) || ('-'==permissionFilter[2] && (statbuf.st_mode & S_IXUSR)))
				{
					continue;
				}
				if(('r'==permissionFilter[3] && !(statbuf.st_mode & S_IRGRP)) || ('-'==permissionFilter[3] && (statbuf.st_mode & S_IRGRP)))
				{
					continue;
				}
				if(('w'==permissionFilter[4] && !(statbuf.st_mode & S_IWGRP)) || ('-'==permissionFilter[4] && (statbuf.st_mode & S_IWGRP)))
				{
					continue;
				}
				if(('x'==permissionFilter[5] && !(statbuf.st_mode & S_IXGRP)) || ('-'==permissionFilter[5] && (statbuf.st_mode & S_IXGRP)))
				{
					continue;
				}

				if(('r'==permissionFilter[6] && !(statbuf.st_mode & S_IROTH)) || ('-'==permissionFilter[6] && (statbuf.st_mode & S_IROTH)))
				{
					continue;
				}
				if(('w'==permissionFilter[7] && !(statbuf.st_mode & S_IWOTH)) || ('-'==permissionFilter[7] && (statbuf.st_mode & S_IWOTH)))
				{
					continue;
				}
				if(('x'==permissionFilter[8] && !(statbuf.st_mode & S_IXOTH)) || ('-'==permissionFilter[8] && (statbuf.st_mode & S_IXOTH)))
				{
					continue;
				}
            }
            printf("%s\n", entryPath);
            *found=1;
        }
    }
    closedir(dir);
}
void parse(char *path)
{
    int fd;
    if((fd=open(path, O_RDONLY))<0)
    {
        perror("Cannot open the file");
        exit(1);
    }
    char magic[5];
    if(read(fd, magic, 4)!=4)
    {
        printf("ERROR\nwrong magic\n");
        close(fd);
        return;
    }
    magic[4]=0;
    if(strcmp(magic, "hzwe"))
    {
        printf("ERROR\nwrong magic\n");
        close(fd);
        return;
    }

    lseek(fd, 2, SEEK_CUR);

    unsigned char version;
    if(read(fd, &version, 1)!=1 || version<97 || version>186)
    {
        printf("ERROR\nwrong version\n");
		close(fd);
		return;
    }

    char nrSections;
    if(read(fd, &nrSections, 1)!=1 || (nrSections!=2 && (nrSections<5 || nrSections>15)))
    {
        printf("ERROR\nwrong sect_nr\n");
		close(fd);
		return;
    }

    short posibilities[]={27, 10, 85, 43, 34, 30};
    section sectionArray[nrSections];
    int ok;

    for(int i=0; i<nrSections; i++)
    {
        read(fd, sectionArray[i].name, 16);
		sectionArray[i].name[16] = 0;
        if(read(fd, &sectionArray[i].type, 2)!=2)
        {
            printf("ERROR\nwrong sect_types\n");
            close(fd);
			return;
        }
        ok=0;
        for(int j=0; j<sizeof(posibilities)/sizeof(short); j++)
        {
            if(sectionArray[i].type==posibilities[j])
            {
                ok=1;
                break;
            }
        }
        if(0==ok)
        {
            printf("ERROR\nwrong sect_types\n");
			return;
        }
        read(fd, &sectionArray[i].offset, 4);
		read(fd, &sectionArray[i].size, 4);
    }
    printf("SUCCESS\n");
    printf("version=%d\n", version);
    printf("nr_sections=%d\n", nrSections);
    for(int i=0; i<nrSections; i++)
    {
        printf("section%d: %s %d %d\n", i+1, sectionArray[i].name, sectionArray[i].type, sectionArray[i].size);
    }
    close(fd);
}
void extract(char *path, char *sectionNr, char *lineNr)
{
    int fd;
    if((fd=open(path, O_RDONLY))<0)
    {
        printf("ERROR\ninvalid file\n");
        exit(1);
    }
    char magic[5];
    if(read(fd, magic, 4)!=4)
    {
        printf("ERROR\ninvalid file\n");
        close(fd);
        return;
    }
    magic[4]=0;
    if(strcmp(magic, "hzwe"))
    {
        printf("ERROR\ninvalid file\n");
        close(fd);
        return;
    }

    lseek(fd, 2, SEEK_CUR);

    unsigned char version;
    if(read(fd, &version, 1)!=1 || version<97 || version>186)
    {
        printf("ERROR\ninvalid file\n");
        close(fd);
        return;
    }

    char nrSections;
    if(read(fd, &nrSections, 1)!=1 || (nrSections!=2 && (nrSections<5 || nrSections>15)))
    {
        printf("ERROR\ninvalid file\n");
        close(fd);
        return;
    }

    short posibilities[]={27, 10, 85, 43, 34, 30};
    section sectionArray[nrSections];
    int ok;

    for(int i=0; i<nrSections; i++)
    {
        lseek(fd, 16, SEEK_CUR);
        if(read(fd, &sectionArray[i].type, 2)!=2)
        {
            printf("ERROR\ninvalid file\n");
            close(fd);
            return;
        }
        ok=0;
        for(int j=0; j<sizeof(posibilities)/sizeof(short); j++)
        {
            if(sectionArray[i].type==posibilities[j])
            {
                ok=1;
                break;
            }
        }
        if(0==ok)
        {
            printf("ERROR\ninvalid file\n");
            return;
        }
        read(fd, &sectionArray[i].offset, 4);
        read(fd, &sectionArray[i].size, 4);
    }

    if(atoi(sectionNr)>nrSections)
    {
        close(fd);
        printf("ERROR\ninvalid file\n");
        return;
    }

    section selectedSection=sectionArray[atoi(sectionNr)-1];
    lseek(fd, selectedSection.offset, SEEK_SET);
    char *buf=(char*)malloc(selectedSection.size+1);
    if(buf==NULL)
    {
        perror("ERROR\nmemory problem\n");
        close(fd);
        return;
    }
    if(read(fd, buf, selectedSection.size)!=selectedSection.size)
    {
        free(buf);
        printf("ERROR\ninvalid file\n");
        close(fd);
        return;
    }
    buf[selectedSection.size]=0;
    char *t=strtok(buf, "\r\n");
    char *linie=(char*)malloc(selectedSection.size+1);
    if(linie==NULL)
    {
        perror("ERROR\nmemory problem\n");
        free(buf);
        close(fd);
        return;
    }
    int lineCount=1;
    while(t!=NULL)
    {
        if(atoi(lineNr)==lineCount)
        {
            strcpy(linie, t);
        }
        lineCount++;
        t=strtok(NULL, "\r\n");
    }
    if(atoi(lineNr)>lineCount)
    {
        free(buf);
        free(linie);
        close(fd);
        printf("ERROR\ninvalid line\n");
        return;
    }
    printf("SUCCESS\n");

    int n=strlen(linie);
    for(int i=n-1; i>=0; i--)
    {
        printf("%c", linie[i]);
    }
    printf("\n");
    free(buf);
    free(linie);
    close(fd);
}
void findall(char *path, int *found)
{
    DIR *dir=NULL;
    struct dirent *entry=NULL;
    struct stat statbuf;
    char entryPath[1024];
    if((dir=opendir(path))==NULL)
    {
        perror("ERROR\ninvalid directory path\n");
        exit(1);   
    }
    while((entry=readdir(dir))!=NULL)
    {
        if(strcmp(entry->d_name, ".") && strcmp(entry->d_name, ".."))
        {
            snprintf(entryPath, sizeof(entryPath), "%s/%s", path, entry->d_name);
            stat(entryPath, &statbuf);
            if(S_ISDIR(statbuf.st_mode))
            {
                findall(entryPath, found);
            }
            if(S_ISREG(statbuf.st_mode))
            {
                int fd;
                if((fd=open(entryPath, O_RDONLY))<0)
                {
                    perror("Cannot open the file");
                    exit(1);
                }
                char magic[5];
                if(read(fd, magic, 4)!=4)
                {
                    close(fd);
                    continue;
                }
                magic[4]=0;
                if(strcmp(magic, "hzwe"))
                {
                    close(fd);
                    continue;
                }

                lseek(fd, 2, SEEK_CUR);

                unsigned char version;
                if(read(fd, &version, 1)!=1 || version<97 || version>186)
                {
                    close(fd);
                    continue;
                }

                char nrSections;
                if(read(fd, &nrSections, 1)!=1 || (nrSections!=2 && (nrSections<5 || nrSections>15)))
                {
                    close(fd);
                    continue;
                }

                short posibilities[]={27, 10, 85, 43, 34, 30};
                section sectionArray[nrSections];
                int ok;

                for(int i=0; i<nrSections; i++)
                {
                    lseek(fd, 16, SEEK_CUR);
                    if(read(fd, &sectionArray[i].type, 2)!=2)
                    {
                        close(fd);
                        continue;
                    }
                    ok=0;
                    for(int j=0; j<sizeof(posibilities)/sizeof(short); j++)
                    {
                        if(sectionArray[i].type==posibilities[j])
                        {
                            ok=1;
                            break;
                        }
                    }
                    if(0==ok)
                    {
                        close(fd);
                        continue;
                    }
                    read(fd, &sectionArray[i].offset, 4);
                    read(fd, &sectionArray[i].size, 4);
                }
                for(int k=0; k<nrSections; k++)
                {
                    section selectedSection=sectionArray[k];
                    lseek(fd, selectedSection.offset, SEEK_SET);
                    char *buf=(char*)malloc(selectedSection.size+1);
                    if(buf==NULL)
                    {
                        close(fd);
                        continue;
                    }
                    if(read(fd, buf, selectedSection.size)!=selectedSection.size)
                    {
                        free(buf);
                        close(fd);
                        continue;
                    }
                    buf[selectedSection.size]=0;

                    int lineCount=0;
                    char *t=strtok(buf, "\r\n");
                    while(t!=NULL)
                    {
                        lineCount++;
                        t=strtok(NULL, "\r\n");
                    }
                    if(lineCount>13)
                    {
                        if(0==*found)
                        {
                            printf("SUCCESS\n");
                            *found=1;
                        }
                        printf("%s\n", entryPath);
                        free(buf);
                        break;
                    }
                    free(buf);
                }
                close(fd);
            }
        }
    }
    closedir(dir);
}
int main(int argc, char *argv[])
{
    if(argc<2)
    {
        perror("ERROR\n");
        return -1;
    }
    if(0==strcmp(argv[1], "variant"))
    {
        showVariant();
    }
    else
    {
        if(0==strcmp(argv[1], "list"))
        {
            int rec=0, found=0;
            char path[1000]="";
            char sizeFilter[1000]="";
            char permissionFilter[1000]="";
            for(int i=2; i<argc; i++)
            {
                if(0==strncmp(argv[i], "path=", 5))
                {
                    strcpy(path, argv[i] + 5);
                }   
                if(0==strcmp(argv[i], "recursive"))
                {
                    rec=1;
                }
                if(0==strncmp(argv[i], "size_smaller=", 13))
                {
                    strcpy(sizeFilter, argv[i] + 13);
                }
                if(0==strncmp(argv[i], "permissions=", 12))
                {

                    strcpy(permissionFilter, argv[i] + 12);
                }
            }
            if(1>=strlen(path))
            {
                perror("ERROR\ninvalid direectory path\n");
                return -1;
            }
            listDir(path, rec, sizeFilter, permissionFilter, &found);
        }
        else
        {
            if(0==strcmp(argv[1], "parse"))
            {
                char path[1000]="";
                strcpy(path, argv[2]+5);
                if(strlen(path)<1)
                {
                    printf("ERROR\ninvalid file path\n");
                    return -1;
                }
                parse(path);

            }
            else
            {
                if(0==strcmp(argv[1], "extract"))
                {
                    char path[1000]="";
                    char sectionNr[1000] = "";
                    char lineNr[1000] = "";
                    for(int i=0; i<argc; i++)
                    {
                        if(0==strncmp(argv[i], "path=", 5))
                        {
                            strcpy(path, argv[i]+5);
                        }
                        if(0==strncmp(argv[i], "section=", 8))
                        {
                            strcpy(sectionNr, argv[i]+8);
                        }
                        if(0==strncmp(argv[i], "line=", 5))
                        {
                            strcpy(lineNr, argv[i]+5);
                        }
                    }
                    extract(path, sectionNr, lineNr);
                }
                else
                {
                    if(0==strcmp(argv[1], "findall"))
                    {
                        int found=0;
                        char path[1000]="";
                        strcpy(path, argv[2]+5);
                        if(strlen(path)<1)
                        {
                            printf("ERROR\ninvalid directory path\n");
                            return -1;
                        }
                        findall(path, &found);
                    }
                }
            }
        }

    }
    return 0;
}
