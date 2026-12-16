#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define MAXOUT 4000
#define MAXCOMMAND 4000
#define MAXPATH 4000
#define MAXLINE 500
#define MAXBUF 4000
#define MAXCATEGORYS 30
#define MAXENTRIES 100

#define PROGNAME "pdfspwn"

// tmp and user gets prepended in main
#define OUTFILE PROGNAME"-tempfile"
// home gets prepended in main
#define DATAPATH "/.local/share/"PROGNAME
#define DBNAME "db"

#define HELPMES PROGNAME"\n-h\n\tPrint this help message\n-a CATEGORY PATH/s\n\tAdd file in PATH/s to CATEGORY\n-d CATEGORY FILE/s\n\tDelete file from list, deletes everything in category if no files are provided\n-l CATEGORY\n\tList files in CATEGORY, list tree if no category is given\n-o CATEGORY\n\tOpens file with dmenu. If no category is provided dmenu will run with every file in database\n"

#define DELIM "|"

#define CATCOLOR "\x1b[31m"
#define ANSI_COLOR_RESET "\x1b[0m"
#define DMENU_NBG "#24283b"
#define DMENU_NFG "#a9b1d6"
#define DMENU_SBG "#7aa2f7"
#define DMENU_SFG "#1d202f"
#define DMENU_FONT "BlexMono Nerd Font:size=12" 

struct stat stbuf = {0};

char dbpath[MAXPATH];
char tmppath[MAXPATH];

void runcommand(char* dest, char* command) {
    int error;
    char commandpipe[MAXCOMMAND];
    sprintf(commandpipe, "%s > %s", command, tmppath);
    error = system(commandpipe);
    if (error)
	printf("Error in running command `$%s`, return value: `%d`\n", command, error);

    FILE* f = fopen(tmppath, "r");
    int i = 0;
    char c = 0;
    while ((c = getc(f)) != EOF) {
	if (++i > MAXOUT) {
	    printf("Warning: output too long stopping at %d\n", MAXOUT);
	    return;
	}
	dest[i-1] = c;
    }
    if (dest[i-1] == '\n')
	dest [i-1] = '\0';
    fclose(f);
}

int delLine(char* file, char* line)
{
    if (stat(file, &stbuf) == -1) {
	printf("Error: file %s does not exist.\n", file);
	return 0;
    }
    char rline[MAXLINE];
    char buf[MAXBUF] = {};

    FILE* f = fopen(file, "r");

    int didDelete = 0;

    while (fgets(rline, MAXLINE, f) != NULL) {
	if (strcmp(rline, line) != 0)
	    strcat(buf, rline);
	else
	    didDelete = 1;
    }
    f = fopen(file, "w");
    fprintf(f, "%s", buf);
    fclose(f);

    return didDelete;
}

void addFile(int argc, char* argv[]) {
    if (argc < 4) {
	printf("Error: Too few arguments to add a file, see -h\n");
	return;
    }
    char filePath[MAXOUT];
    char command[MAXCOMMAND];

    FILE* f = fopen(dbpath, "a");
    for (int i = 3; i<argc; i++) {
	sprintf(command, "readlink -f \"%s\"", argv[i]);
	runcommand(filePath, command);
	if (stat(filePath, &stbuf) == -1)
	    printf("Warning: file %s doesnt exist, skipping...\n", argv[i]);
	else {
	    fprintf(f, "%s"DELIM"%s\n", argv[2], filePath);
	}
    }
    fclose(f);
}

void delCat(char* cat) {
    FILE* f = fopen(dbpath, "r");
    char line[MAXLINE];
    int didDel = 0;
    while(fgets(line, MAXLINE, f) != NULL) {
	if (strcspn(line, DELIM) > (unsigned long)(strstr(line, cat)-line)) {
	    delLine(dbpath, line);
	    didDel = 1;
	}
    }
    if (!didDel)
	printf("Warning: category `%s` didn't exist so nothing happened :/\n", cat);
}

void delFile(int argc, char* argv[]) {
    char line[MAXLINE];
    int didDelete = 0;
    for (int i = 3; i<argc; i++) {
	sprintf(line, "%s"DELIM"%s\n", argv[2], argv[i]);
	if (delLine(dbpath, line))
	    didDelete = 1;
    }
    if(!didDelete)
	printf("Warning: None of the files provided existed in database so nothing happened :/\n");
}

void del(int argc, char* argv[]) {
    if (argc < 4)
	delCat(argv[2]);
    else
	delFile(argc, argv);

}

void listcat(char* category) {
    FILE* f = fopen(dbpath, "r");
    char line[MAXLINE];

    char entries[MAXENTRIES][MAXLINE] = {""};
    int entry = 0;
    while (fgets(line, MAXLINE, f) != NULL) {
	if (strcmp(strtok(line, DELIM), category) == 0) {
	    strcpy(entries[entry++], strtok(NULL, DELIM));
	    *strchr(entries[entry-1], '\n') = '\0';
	}
    }
    if (entry == 0) {
	printf("Error: category %s has zero entries\n", category);
	return;
    }
    printf(CATCOLOR"%s\n"ANSI_COLOR_RESET, category);
    for (int i = 0; i<entry; i++)
	printf("%s── %s\n", (i==(entry-1)) ? "└" : "├", entries[i]);
}

void listtree() {
    FILE* f = fopen(dbpath, "r");

    char entries[MAXCATEGORYS][MAXENTRIES+1][MAXLINE] = {""};

    // Index entries arrays corresponding their category
    int foundCats = 0;
    char line[MAXLINE];
    char* catptr;
    char* entryptr;
    int catspot;
    while (fgets(line, MAXLINE, f) != NULL) {
	catptr = strtok(line, DELIM);
	entryptr = strtok(NULL, DELIM);
	catspot = -1;
	for (int i = 0; i<foundCats; i++) {
	    if (strcmp(entries[i][0], line) == 0)
		catspot = i;
	}
	if (catspot == -1) {
	    catspot = foundCats++;
	    strcpy(entries[catspot][0], catptr);
	}
	for (int i = 1; i<MAXENTRIES+1; i++) {
	    if (strlen(entries[catspot][i]) == 0) {
		*strchr(entryptr, '\n') = '\0';
		strcpy(entries[catspot][i], entryptr);
		break;
	    }
	}
    }

    int entry;
    for (int i = 0; i<foundCats; i++) {
	printf(CATCOLOR"%s\n"ANSI_COLOR_RESET, entries[i][0]);
	entry = 1;
	while(strlen(entries[i][entry]) != 0) {
	    printf("%s── %s\n", (strlen(entries[i][entry+1]) == 0) ? "└" : "├", entries[i][entry]);
	    entry++;
	}
    }
}

void list(int argc, char* argv[]) {
    if (argc == 2)
	listtree();
    else
	listcat(argv[2]);
}

char* dmenuRun(char* in, char* out) {
    char command[MAXCOMMAND];
    sprintf(command, "echo \"%s\" | dmenu -l 10 -i -fn \""DMENU_FONT"\" -nb \""DMENU_NBG"\" -nf \""DMENU_NFG"\" -sb \""DMENU_SBG"\" -sf \""DMENU_SFG"\"", in);
    runcommand(out, command);
    return out;
}

void dmenuAll() {
    char entries[MAXENTRIES*MAXLINE];
    FILE* f = fopen(dbpath, "r");
    char line[MAXLINE];
    while(fgets(line, MAXLINE, f) != NULL) {
	strtok(line, DELIM);
	strcat(entries, strtok(NULL, DELIM));
    }
    char entry[MAXOUT] = {""};

    dmenuRun(entries, entry);
    char command[MAXCOMMAND];
    sprintf(command, "zathura \"%s\"", entry);
    system(command);
}
void dmenuCat(char* cat) {
    char entries[MAXENTRIES*MAXLINE];
    FILE* f = fopen(dbpath, "r");
    char line[MAXLINE];
    while(fgets(line, MAXLINE, f) != NULL) {
	if (strcmp(strtok(line, DELIM), cat) == 0)
	    strcat(entries, strtok(NULL, DELIM));
    }
    char entry[MAXOUT] = {""};

    dmenuRun(entries, entry);
    char command[MAXCOMMAND];
    sprintf(command, "zathura \"%s\"", entry);
    system(command);
}

void open(int argc, char* argv[]) {
    if (argc == 2)
	dmenuAll();
    else if (argc == 3)
	dmenuCat(argv[2]);
    else
	printf("Error: Too many arguments for -o\n");
}

int main(int argc, char* argv[]) {
    // tmp file for running commands (has to go before any command is run
    char user[MAXLINE];
    strcpy(user, getenv("USER"));
    sprintf(tmppath, "/tmp/%s-"OUTFILE, user);
    // database file and dir
    char home[MAXLINE];
    strcpy(home, getenv("HOME"));
    sprintf(dbpath, "%s"DATAPATH, home);

    char command[MAXCOMMAND];
    if (stat(dbpath, &stbuf) == -1) {
	printf(PROGNAME" requires a database, which will be created in %s. Is this acceptable? [y/n]\n", dbpath);
	if (getchar() == 'y') {
	    sprintf(command, "mkdir %s", dbpath);
	    system(command);
	    strcat(dbpath, "/"DBNAME);
	    sprintf(command, "touch %s", dbpath);
	    system(command);
	    printf("Directory has been created, continuing...\n");
	} else {
	    printf("Exiting...\n");
	    return 0;
	}
    } else {
	strcat(dbpath, "/"DBNAME);
    }

    if (argc == 1)
	printf(HELPMES);
    else if (strcmp(argv[1], "-h") == 0)
	printf(HELPMES);
    else if (strcmp(argv[1], "-a") == 0)
	addFile(argc, argv);
    else if (strcmp(argv[1], "-d") == 0)
	del(argc, argv);
    else if (strcmp(argv[1], "-l") == 0)
	list(argc, argv);
    else if (strcmp(argv[1], "-o") == 0)
	open(argc, argv);
    else
	printf("Error: Incorrect option, %s, try -h for help\n", argv[1]);

    return 0;
}
