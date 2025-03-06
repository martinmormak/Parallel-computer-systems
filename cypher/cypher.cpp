#include <cstdio>
#include <stdio.h>
#include <tbb/tbb.h>
#include <iostream>
#include <chrono>
#include <tbb/global_control.h>

#define MAX_LENGTH 500000

const char* CHARSET = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";


void encrypt_block(char* block, const char* key);
void decrypt_block(char* block, const char* key);

void load_text(char* plain_text);
void load_key(char* key);

void read_file(FILE* input, char* buffer);
void write_file(FILE* output, char* buffer);

char** separate_text(char* text, int parts);

void sequential(char option, char* plain_text, char* key);
void parallel(char option, char* plain_text, char* key);

using namespace std;
using namespace std::chrono;


FILE* output;
int main(int argc, char * argv[]){

    if(argc < 5){
        printf("Inccorect amount of input parameters!\n");
        return(-1);
    }

    char* file_name = argv[2];
    char plain_text[MAX_LENGTH];
    char* key = argv[4];

    FILE* input = fopen(file_name,"r");
    output = fopen(argv[3],"w+");

    read_file(input, plain_text);
    fclose(input);
    
    char option = argv[1][0];
    if(option != 'e' && option != 'E' && option != 'd' && option != 'D'){
        printf("Incorrect first argument, can only be E or D. \n");
        exit(-1);
    }

    sequential(option, plain_text, key);
    parallel(option, plain_text, key);

    fclose(output);
    return 0;
}

void sequential(char option, char* plain_text, char* key){

    auto start = high_resolution_clock::now();
    if(option == 'e' || option == 'E'){
        encrypt_block(plain_text, key);
        printf("File succesfully encrypted\n");
    }
    else{
        decrypt_block(plain_text,key);
        printf("File succesfully decrypted\n");
    }

    auto end = high_resolution_clock::now();    
    auto duration = duration_cast<microseconds>(end - start);

    cout << "Execution time sequential: " << duration.count() << " microseconds" << endl;

    write_file(output,plain_text);
}

void parallel(char option, char* plain_text, char* key){
    
    int block_count = 80;
    tbb::global_control gc(tbb::global_control::max_allowed_parallelism, block_count);

    auto start = high_resolution_clock::now();
    char** text = separate_text(plain_text, block_count);

    
    if(option == 'e' || option == 'E'){
        tbb::parallel_for(0, block_count, [&](int block) {
			encrypt_block(text[block],key);
		});
        printf("File succesfully encrypted\n");
    }
    else{
        tbb::parallel_for(0, block_count, [&](int block) {
			decrypt_block(text[block],key);
		});
        printf("File succesfully decrypted\n");
    }

    auto end = high_resolution_clock::now();    
    auto duration = duration_cast<microseconds>(end - start);


    if (text) {
        for (int i = 0; i < block_count; ++i) {
            write_file(output, text[i]);
            free(text[i]); 
        }
        free(text); 
    }

    cout << "Execution time parallel: " << duration.count() << " microseconds" << endl;
}

char** separate_text(char* text, int parts){
    if (parts <= 0) return nullptr; 

    size_t text_length = strlen(text);
    size_t block_size = (text_length + parts - 1) / parts;  

    char** blocks = (char**)malloc(parts * sizeof(char*));
    if (!blocks) return nullptr;

    for (int i = 0; i < parts; ++i) {

        blocks[i] = (char*) malloc(block_size + 1); 
        if (!blocks[i]) return nullptr; 

        strncpy(blocks[i], text + i * block_size, block_size);
        blocks[i][block_size] = '\0'; 
    }

    return blocks;
}

int get_index(char letter){
    for(size_t idx = 0; idx < strlen(CHARSET); idx++){
        if(letter == CHARSET[idx]) return idx;
    }

    return -1;
}

char encrypt_letter(char letter, char keyChar) {
    
    int index = get_index(letter);
    if (index == -1) return letter;

    int shift = abs(keyChar - '0') % 62; 

    size_t newIndex = (index + shift) % 62;
    return CHARSET[newIndex];
}

char decrypt_letter(char letter, char keyChar) {

    int index = get_index(letter);
    if (index == -1) return letter;

    int shift = abs(keyChar - '0') % 62; 

    size_t newIndex = (index + 62 - shift) % 62; 
    return CHARSET[newIndex];
}



void encrypt_block(char* block, const char* key){

    int key_length = strlen(key);
    for(size_t idx = 0; idx < strlen(block); idx++ ){
        block[idx] = encrypt_letter(block[idx],key[idx % key_length]);
    }
}

void decrypt_block(char* block, const char* key){
    
    int key_length = strlen(key);
    for(size_t idx = 0; idx < strlen(block); idx++ ){
        block[idx] = decrypt_letter(block[idx],key[idx % key_length]);
    }
}


void read_file(FILE* input, char* buffer){

    int idx = 0;
    char ch;
    while ((ch = fgetc(input)) != EOF) {
        buffer[idx] = ch;
        idx++;
    }

    buffer[idx] = '\0';
}

void write_file(FILE* output, char* buffer){

    for(size_t idx = 0; idx < strlen(buffer); idx++){
        fputc(buffer[idx], output);
    }
}