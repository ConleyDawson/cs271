/****************************************
 * C-ploration 4 for CS 271
 * 
 * [NAME] Conley Dawson
 * [TERM] FALL 2026
 * 
 ****************************************/
#include "parser.h"
#include <stdbool.h>
#include <string.h>
#include "error.h"
#include "symtable.h"
#include "hack.h"
#include <stdlib.h>


/* Function: strip
 * -------------
 * remove whitespace and comments from a line
 *
 * s: the char* string to strip
 *
 * returns: the stripped char* string
 */
char *strip(char *s){	

	char s_new[strlen(s) + 1];
	unsigned int i = 0;

	for (char *s2 = s; *s2; s2++) {
		if (*s2 == '/' && *(s2+1) == '/') {
			break;
		} else if (!isspace(*s2)) {
			s_new[i++] = *s2;
		}
	}

	s_new[i] = '\0';

	strcpy(s, s_new);
	
    return s;	
}

/* Function: parse
 * -------------
 * iterate each line in the file and strip whitespace and comments. 
 *
 * file: pointer to FILE to parse and an emtpy instruction array
 *
 * returns: the number of instructions
 */
int parse(FILE * file, instruction *instructions) {
	
	char line[MAX_LINE_LENGTH];
	unsigned int line_num = 0;
	unsigned int instr_num = 0;
	instruction instr;

	add_predefined_symbols();

	while (fgets(line, sizeof(line), file)) {
		line_num++;
		if (instr_num > MAX_INSTRUCTIONS) {
			exit_program(EXIT_TOO_MANY_INSTRUCTIONS, MAX_INSTRUCTIONS + 1);
		}
		strip(line);
		if (!*line) continue;
		char inst_type = '\0';
		if (is_Atype(line)) {

			inst_type = 'A';
			a_instruction a_instr = instr.instruction_content.a_instruction;
			if (!parse_A_instruction(line, &a_instr)) {
				exit_program(EXIT_INVALID_A_INSTR, line_num, line);
			}
			instr.type = A_TYPE;

			printf("A: %d\n", a_instr.is_addr ? a_instr.location.address : a_instr.location.label);

		} else if (is_label(line)) {

			inst_type = 'L';
			char label[MAX_LINE_LENGTH];
			extract_label(line, label);
			if (!isalpha(label[0])) {
				exit_program(EXIT_INVALID_LABEL, line_num, label);
			}
			if (symtable_find(label) != NULL) {
				exit_program(EXIT_SYMBOL_ALREADY_EXISTS, line_num, label);
			}
			strcpy(line, label);
			symtable_insert(label, instr_num);
			continue;

		} else if (is_Ctype(line)) {
			inst_type = 'C';

			char* tmp_line = malloc(MAX_LINE_LENGTH);
			strcpy(tmp_line, line);

			c_instruction *c_instr = &instr.instruction_content.c_instruction;

			parse_C_instruction(tmp_line, c_instr);

			if (c_instr->dest == DEST_INVALID) {
				exit_program(EXIT_INVALID_C_DEST, line_num, line);
			}
			if (c_instr->comp == COMP_INVALID) {
				exit_program(EXIT_INVALID_C_COMP, line_num, line);
			}
			if (c_instr->jump == JMP_INVALID) {
				exit_program(EXIT_INVALID_C_JUMP, line_num, line);
			}
			instr.type = C_TYPE;

			printf("C: d=%d, c=%d, j=%d\n", c_instr->dest, c_instr->comp, c_instr->jump);

		}
		// printf("%u: %c  %s\n", instr_num, inst_type, line);
		instructions[instr_num++] = instr;
	}

	return instr_num;
}

bool is_Atype(const char *line) {
	return (line[0] == '@');
}

bool is_label(const char *line) {
	int last = strlen(line) - 1;
	return (line[0] == '(' && line[last] == ')');
}

bool is_Ctype(const char *line) {
	return (!is_Atype(line) && !is_label(line));
}

char *extract_label(const char *line, char* label) {
	// copy the contents of line to label
	strcpy(label, line);
	// get the length of the label
	// for example, "(LABEL)" is 7
	int length = strlen(label);
	// remove the first character "(" by moving everything left 1
	for (int i = 0; i < length; i++) {
		label[i] = label[i + 1];
	}
	int last = strlen(label) - 1;
	// remove the last character ")"
	label[last] = '\0';

	return label;
}

void add_predefined_symbols() {
	for (int i = 0; i < NUM_PREDEFINED_SYMBOLS; i++) {
		predefined_symbol symbol = predefined_symbols[i];
		symtable_insert(symbol.name, symbol.address);
	}
}

bool parse_A_instruction(const char *line, a_instruction *instr) {
	unsigned int length = strlen(line);
	// skip the usual +1 because we are ignoring the @ char
	char* s = malloc(length);
	// the +1 skips the first @ character
	strcpy(s, line + 1);

	char *s_end = NULL;

	// this means string-to-long in base 10
	long result = strtol(s, &s_end, 10);

	if (strcmp(s, s_end) == 0) {
		// this means we have a string
		char* label = &instr->location.label;
		label = malloc(length);
		strcpy(label, s);
		instr->is_addr = false;
	} else if (*s_end != 0) {
		// this case happens if there is a mix of strings and integers
		// for our purposes, this means an invalid label
		return false;
	} else {
		// this final case means we have a number
		instr->location.address = result;
		instr->is_addr = true;
	}

	return true;
}

void parse_C_instruction(char *line, c_instruction *instr) {
	char* s = ";";
	// Use strtok to split the string
	char* temp = strtok(line, s);
	char* jump = strtok(NULL, s);

	s = "=";
	char* dest = strtok(temp, s);
	char* comp = strtok(NULL, s);

	if (comp == NULL) {
		comp = malloc(strlen(dest));
		strcpy(comp, dest);
		dest = NULL;
	}

	int a;
	instr->jump = str_to_jumpid(jump);
	instr->comp = str_to_compid(comp, &a);
	instr->a = a;
	instr->dest = str_to_destid(dest);
}
