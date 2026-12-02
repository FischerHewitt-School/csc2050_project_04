#define _GNU_SOURCE
#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/resource.h>
#include<sys/wait.h>
#include<fcntl.h>
void limit_fork(rlim_t max_procs){
	struct rlimit rl;
	if (getrlimit(RLIMIT_NPROC, &rl))
	{
		perror("getrlimit");
		exit(-1);
	}
	rl.rlim_cur = max_procs;
	if (setrlimit(RLIMIT_NPROC, &rl)){
		perror("setrlimit");
		exit(-1);
	}
}

// Purpose: to convert a string into a long
// Input: string
// output: long
// result: returns a long if successful or exits code
long string_to_long(char* str){
	char *endptr;
        long num;
        num = strtol(str, &endptr, 10);
        if (endptr == str || *endptr != '\0' || num < 1){
                printf("Invalid Argument\n");
                exit(1);
        }
	return num;
}

//Purpose: to get the arguments from the line
//Input: string
//Output: array of strings
//result: returns an array of string arguments, or returns null if there are any formatting errors
char **get_arguments(char *buffer){
	int first_arg_length = 0; // the length of the first argument
	int second_arg_length = 0; // length of the second argument
	int str_length = 0; // current arguments length
	int spaces_count = 0; // how many spaces are in the line
	int i = 0; // used to index through buffer
	char ch; // stores what cahracter we are looking at
	
	// Array that will be returned with pointers to the two or three separate arguments
	char **arguments = malloc(3 * sizeof(char*));

	if (arguments == NULL){
		printf("Error: Failed tp initialize arguments double pointer\n");
		return NULL;
	}
	// Go through each character
	while (( ch = *(buffer + i)) != '\n' && ch != '\0'){
		// Count the amount of spaces
		// get the first argument length
		// get the second argument length
		if (ch == ' '){
			if (spaces_count == 0){
				first_arg_length = str_length;
				spaces_count++;
				str_length = 0;
			} else if (spaces_count == 1) {
				second_arg_length = str_length;
				spaces_count++;
				str_length = 0;
			} else {
				printf("Error: too many arguments provided\n");
				free(arguments);
				return NULL;
			}
		} else {
			str_length++;
		}
		i++;
	}
	if (spaces_count == 1){
		second_arg_length = str_length;
	}
	// if there are not enough spaces, not enough characters, or the lengths of the arguments
	// are not long enough then print error
	if (spaces_count < 1 || i < 3 || first_arg_length == 0 || second_arg_length == 0){
		printf("Error: invlaid argument.\n");
                free(arguments);
		return NULL;
	}
	// error if spaces count is 2 and the last arguments length is 0
	if (spaces_count == 2 && str_length == 0){
		printf("Error: invlaid argument. Spaces == 2, str_length ==0\n");
                free(arguments);
                return NULL;
        }
	// Set up the array of strings
	char *name = calloc(first_arg_length + 1, sizeof(char));
	if (name == NULL){
		printf("Error: failed to initialze name pointer\n");
		free(arguments);
		return NULL;
	}
	
	char *url = calloc(second_arg_length + 1, sizeof(char));
	if (url == NULL){
                printf("Error: failed to initialze url pointer\n");
		free(name);
		free(arguments);
                return NULL;
        }
	*(arguments) = name;
	*(arguments + 1) = url;
	*(arguments + 2) = NULL;
	if (spaces_count == 2){
		char *max_sec = calloc(str_length + 1, sizeof(char));
		if (max_sec == NULL){
			printf("Error: failed to initialze url pointer\n");
			free(name);
			free(url);
			free(arguments);
			return NULL;
		}
		*(arguments + 2) = max_sec;
        }
	i = 0;
	spaces_count = 0;
	// copy over characters into the array of strings
	while (( ch = *(buffer + i)) != '\n' && ch != '\0'){
		if (ch == ' '){
			spaces_count++;
		} else {
			if (spaces_count == 0){
				*(*(arguments + spaces_count) + i) = ch;
			} else if (spaces_count == 1){
				*(*(arguments + spaces_count) + (i - first_arg_length - 1)) = ch;
			} else {
				*(*(arguments + spaces_count) + 
						i - (first_arg_length + second_arg_length+ 2)) = ch;
		
			}
		}
		i++;
	}
	return arguments;

}



int main(int argc, char *argv[]){
	if (argc != 3){
		printf("Not Exactly Two Arguments\n");
		return 1;
	}
	
	long max_process = string_to_long(argv[2]);

	limit_fork(100);

	FILE *fp = fopen(argv[1], "r");
	if (fp == NULL){
		perror("Error in opening file\n");
		exit(1);
	}
	char **arguments = NULL;// array of arguments
	int line_number = 0;// line we are processing
	int processess_running = 0;//number of currentt processess running
	while (line_number > -1){
		
		if (processess_running < max_process){
			size_t bufsize = 0;
			char *buffer = NULL;
			ssize_t characters = 0;
			if ( ( characters = getline(&buffer, &bufsize, fp) ) != -1 ){
				// Split into Arguments
				line_number++;
				arguments = get_arguments(buffer);

				if (arguments == NULL){
					printf("Error: File has invalid arguments\n");
					return 1;
				}
				free(buffer);
				// Create New Chilid
				int cid = fork();
				
				if (cid < 0){
					perror("Fork Failed");
					free(*arguments);
					free(*(arguments + 1));
					if (*(arguments + 2) != NULL){free(*(arguments+2));}
					free(arguments);
					fclose(fp);
					while (processess_running){
                				if (wait(NULL) > 0){
                        				processess_running--;
                				}
        				}		
					return 1;
				// Child carries out process
				} else if (cid == 0) {
					if (arguments[2] != NULL){
						execlp("curl", "curl", "-m", arguments[2],
							       	"-o", arguments[0],
							       "-s", arguments[1],
							       NULL);
					} else {
						execlp("curl", "curl", "-o", arguments[0],
							"-s", arguments[1], NULL);
					}
					// if execlp fails
					perror("Execlp");
					free(*arguments);
					free(*(arguments + 1));
					if (*(arguments + 2) != NULL){free(*(arguments+2));}
					free(arguments);
					exit(1);

				} else {
					// Parent Increases the amount of processess running
					processess_running++;
					// Print the child process ID
					printf("Process %d processing line #%d\n",cid, line_number);
					free(*arguments);
                                        free(*(arguments + 1));
                                        if (*(arguments + 2) != NULL){free(*(arguments+2));}
                                        free(arguments);
				}
				
			} else {
				free(buffer);
				break;
			}
		} else {
			// Wait for a process to finish before starting a new one
			if (wait(NULL) > 0){
				processess_running--;
			}
		}
	}
	// clear all the processess
	while (processess_running){
		if (wait(NULL) > 0){
			processess_running--;
		}
	}	
	fclose(fp);
	return 0;

}
