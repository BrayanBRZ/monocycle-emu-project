#ifndef DECODER_H
#define DECODER_H

#include <string>
#include <vector>
#include <cstdint>

class Decoder {
public:
    // O construtor da nossa classe
    Decoder();

    // O ponto de entrada público que executa toda a lógica
    void run(int argc, char* argv[]);

private:
    // --- Dados Internos ---
    // Usamos std::vector e std::string do C++
    static const std::vector<std::string> reg_names;
    static const std::vector<std::string> r_opcodes;
    static const std::vector<std::string> i_opcodes;

    // --- Funções Internas ---
    void print_instruction_bits(uint16_t instr);
    void decode_instruction(uint16_t instr);
    
    // Retorna std::string em vez de char*
    std::string find_bin_file(); 

    // O coração do programa que lê e processa o arquivo
    void process_file(const std::string& filename);
};

#endif // DECODER_H