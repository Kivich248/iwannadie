#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#ifndef KMS_ME_FUNCTIONS_H
#define KMS_ME_FUNCTIONS_H

typedef struct usel {
	uint8_t symbol;
	uint64_t freq;
	struct usel *left, *right;
} usel;
typedef struct {
	FILE *file;
	uint8_t byte;
	int bits;
} BitWriter;

uint64_t count_chastot(const char *input_file, uint64_t freq[256]);
int usel_type(const usel *usel);
usel init_leaves(uint8_t symbol, uint64_t freq);
int init_min_heap(usel min_heap[256], const uint64_t chastota[256]);
void sort_leaves(usel min_heap[256], int heap_size);
int sort_heap(usel heap[256], int heap_size, usel vusel);
usel create_internal_node(usel left, usel right);
int generate_codes(const usel *node, char *code, int depth, char *codes[256]);
BitWriter bit_write_val(BitWriter bw, int bit);
BitWriter bit_flush_val(BitWriter bw);
uint64_t encode_file(const char *input_path, const char *output_path, usel *root, const uint64_t freq[256]);
uint64_t read_chastota_table(const char *compressed_path, uint64_t chastota[256]);
uint64_t decode_file(const char *input_decode_path, const char *output_path, usel *root, const uint64_t freq[256]);
uint64_t compare_files_bitwise(const char *input_path, const char *proverka_path);
float get_file_size_ftell(const char* file1, const char* file2);
void print_chastota(const uint64_t chastota[256]);
void print_code_lengths(char *codes[256]);
void print_huffman_codes(char *codes[256]);
int is_file_empty(const char *input_file);



#endif //KMS_ME_FUNCTIONS_H