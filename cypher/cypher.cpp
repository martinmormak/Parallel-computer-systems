#include <cstdio>
#include <stdio.h>
#include <tbb/tbb.h>
#include <iostream>
#include <chrono>
#include <tbb/global_control.h>
#include <unistd.h>

#define MAX_LENGTH 5000000

const char* CHARSET = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";


void encrypt_block(char* block, const char* key);
void decrypt_block(char* block, const char* key);

void load_text(char* plain_text);
void load_key(char* key);

void read_file(FILE* input, char* buffer);
void write_file(FILE* output, char* buffer);

char** separate_text(char* text, int parts);

void sequential(char option, char* plain_text, char* key);
void parallel(char option, char* plain_text, char* key, int block_count);

void launch_testing(char* plain_text, char* key);


using namespace std;
using namespace std::chrono;


FILE* output;
FILE* input;
char* input_file;
char* output_file;

int parralel_time[2][4] = {{0, 0, 0, 0}, {0, 0, 0, 0}};
int sequential_time[2] = {0, 0};

int main(int argc, char * argv[]){

    if(argc < 5){
        printf("Inccorect amount of input parameters!\n");
        return(-1);
    }

    input_file = argv[2];
    output_file = argv[3];

    char plain_text[MAX_LENGTH];
    char* key = argv[4];

    input = fopen(input_file,"r");
    output = fopen(output_file,"w");

    read_file(input, plain_text);
    fclose(input);
    
    char option = argv[1][0];
    if(option != 'e' && option != 'E' && option != 'd' && option != 'D' && option != 't' && option != 'T'){
        printf("Incorrect first argument, can only be E, D or T.\n");
        exit(-1);
    }

    if(option == 't' || option == 'T'){
        launch_testing(plain_text,key);
    }
    else{
        parallel(option, plain_text, key, 8);
        fclose(output);
    }
    
    return 0;
}

void print_results(int run_count){

    long seq_e = sequential_time[0] / run_count;
    long seq_d = sequential_time[1] / run_count;

    long par_e_2 = parralel_time[0][0] / run_count;
    long par_e_4 = parralel_time[0][1] / run_count;
    long par_e_6 = parralel_time[0][2] / run_count;
    long par_e_8 = parralel_time[0][3] / run_count;


    long par_d_2 = parralel_time[1][0] / run_count;
    long par_d_4 = parralel_time[1][1] / run_count;
    long par_d_6 = parralel_time[1][2] / run_count;
    long par_d_8 = parralel_time[1][3] / run_count;

    cout << endl;

    cout << "Sequential encrypt time (average): " << seq_e << " microseconds\n";
    cout << endl;
    cout << "Sequential decrypt time (average): " << seq_d << " microseconds\n";

    cout << endl << endl;

    cout << "Parallel encrypt time 2 threads (average): " << par_e_2 << " microseconds\n";
    cout << "Parallel encrypt time 4 threads (average): " << par_e_4 << " microseconds\n";
    cout << "Parallel encrypt time 6 threads (average): " << par_e_6 << " microseconds\n";
    cout << "Parallel encrypt time 8 threads (average): " << par_e_8 << " microseconds\n";
    cout << endl;
    cout << "Parallel decrypt time 2 threads (average): " << par_d_2 << " microseconds\n";
    cout << "Parallel decrypt time 4 threads (average): " << par_d_4 << " microseconds\n";
    cout << "Parallel decrypt time 6 threads (average): " << par_d_6 << " microseconds\n";
    cout << "Parallel decrypt time 8 threads (average): " << par_d_8 << " microseconds\n";

}

void launch_testing(char* plain_text, char* key){

    int run_count = 5;
    //Parelel encrypt benchmark
    for(int thread_count = 2; thread_count < 9; thread_count+=2){
        for(int run = 0; run < run_count; run++){
            parallel('e', plain_text, key, thread_count);
            fseek(output, 0, SEEK_SET);
        }

    }

    //Sequential encrypt benchmark
    for(int run = 0; run < run_count; run++){
        sequential('e', plain_text, key);
        fseek(output, 0, SEEK_SET);
    }

    fclose(output);

    output = fopen(input_file,"w");
    input = fopen(output_file, "r");

    read_file(input, plain_text);
    fclose(input);

    //Parelel decrypt benchmark
    for(int thread_count = 2; thread_count < 9; thread_count+=2){

        for(int run = 0; run < run_count; run++){
            parallel('d', plain_text, key, thread_count);
            fseek(output, 0, SEEK_SET);
        }

    }

    //Sequential decrypt benchmark
    for(int run = 0; run < run_count; run++){
        sequential('d', plain_text, key);
        fseek(output, 0, SEEK_SET);
    }

    fclose(output);

    print_results(run_count);

}

void sequential(char option, char* plain_text, char* key) {
    char* text_copy = new char[strlen(plain_text) + 1];
    strcpy(text_copy, plain_text);  

    auto start = high_resolution_clock::now();

    if (option == 'e' || option == 'E') encrypt_block(text_copy, key);
    else decrypt_block(text_copy, key);
    

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start);

    if(option == 'e' ) sequential_time[0] = duration.count();
    else               sequential_time[1] = duration.count();

    write_file(output, text_copy);

    delete[] text_copy;  
}


void parallel(char option, char* plain_text, char* key, int block_count){
    
    tbb::global_control gc(tbb::global_control::max_allowed_parallelism, block_count);

    auto start = high_resolution_clock::now();
    char** text = separate_text(plain_text, block_count);

    
    if(option == 'e' || option == 'E'){
        tbb::parallel_for(0, block_count, [&](int block) {
			encrypt_block(text[block],key);
		});
    }
    else{
        tbb::parallel_for(0, block_count, [&](int block) {
			decrypt_block(text[block],key);
		});
    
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

    int time_idx = (block_count / 2) - 1;
    if(option == 'e' ) parralel_time[0][time_idx] = duration.count();
    else               parralel_time[1][time_idx] = duration.count();
    
    //cout << "Execution time parallel: " << duration.count() << " microseconds" << endl;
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