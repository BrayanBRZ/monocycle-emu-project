#include "Decoder.h"
#include <iostream>
#include <fstream>
#include <filesystem> // Para ler diretórios de forma moderna
#include <iomanip>    // Para formatar a saída (hex, setw, etc.)
#include <vector>

// Inicialização dos membros estáticos (equivalente às variáveis globais)
const std::vector<std::string> Decoder::reg_names = {
    "r0", "r1", "r2", "r3", "r4", "r5", "r6", "r7"
};

const std::vector<std::string> Decoder::r_opcodes = {
    "add", "sub", "mul", "div", "cmp_equal", "cmp_neq", "cmp_less", "cmp_greater",
    "cmp_less_eq", "cmp_greater_eq", "and", "or", "xor", "shl", "shr", "load",
    "store", "Op17", "Op18", "Op19", "Op20", "Op21", "Op22", "Op23", "Op24",
    "Op25", "Op26", "Op27", "Op28", "Op29", "Op30", "Op31", "Op32", "Op33",
    "Op34", "Op35", "Op36", "Op37", "Op38", "Op39", "Op40", "Op41", "Op42",
    "Op43", "Op44", "Op45", "Op46", "Op47", "Op48", "Op49", "Op50", "Op51",
    "Op52", "Op53", "Op54", "Op55", "Op56", "Op57", "Op58", "Op59", "Op60",
    "Op61", "Op62", "syscall"
};

const std::vector<std::string> Decoder::i_opcodes = {
    "jump", "jump_cond", "---", "mov"
};


// Construtor (pode ficar vazio)
Decoder::Decoder() {}

// A função que controla o fluxo principal
void Decoder::run(int argc, char* argv[]) {
    std::string filename;

    if (argc > 1) {
        filename = argv[1];
    } else {
        filename = find_bin_file();
        if (filename.empty()) {
            std::cerr << "Nenhum arquivo .bin encontrado no diretório atual." << std::endl;
            return;
        }
        std::cout << "Arquivo encontrado: " << filename << "\n---\n";
    }

    process_file(filename);
}

// Função principal de processamento
void Decoder::process_file(const std::string& filename) {
    // Usamos ifstream (input file stream) do C++
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        std::cerr << "Erro ao abrir o arquivo binário: " << filename << std::endl;
        return;
    }

    uint16_t instr;
    int address = 0;

    // file.read() é o equivalente C++ de fread()
    // O loop continua enquanto a leitura for bem-sucedida
    while (file.read(reinterpret_cast<char*>(&instr), sizeof(instr))) {
        // Usamos std::cout e manipuladores de stream para formatar
        std::cout << std::setw(2) << std::setfill('0') << address++ << ": "
                  << "0x" << std::setw(4) << std::setfill('0') << std::hex << instr
                  << " | ";
        
        // Coloca o stream de volta em modo decimal para a próxima parte
        std::cout << std::dec; 

        decode_instruction(instr);
    }
    // O arquivo é fechado automaticamente quando 'file' sai do escopo (RAII)
}

// Lógica de decodificação, agora usando std::cout
void Decoder::decode_instruction(uint16_t instr) {
    print_instruction_bits(instr);
    
    int format = (instr >> 15) & 0x1;

    if (format == 0) {
        int opcode = (instr >> 9) & 0x3F;
        int rd = (instr >> 6) & 0x7;
        int rs1 = (instr >> 3) & 0x7;
        int rs2 = instr & 0x7;

        if (opcode == 15) { // load
            std::cout << "load " << reg_names[rd] << ", [" << reg_names[rs1] << "]";
        } else if (opcode == 16) { // store
            std::cout << "store [" << reg_names[rs1] << "], " << reg_names[rs2];
        } else if (opcode == 63) { // syscall
            std::cout << "syscall";
        } else if (opcode < 64 && !r_opcodes[opcode].empty()) {
            std::cout << r_opcodes[opcode] << " " << reg_names[rd] << ", " << reg_names[rs1] << ", " << reg_names[rs2];
        } else {
            std::cout << "unknown R opcode: " << opcode;
        }
    } else {
        int opcode = (instr >> 13) & 0x3;
        int reg = (instr >> 10) & 0x7;
        int imm = instr & 0x3FF;

        if (opcode == 0) { // jump
            std::cout << "jump " << imm;
        } else if (opcode == 1) { // jump_cond
            std::cout << "jump_cond " << reg_names[reg] << ", " << imm;
        } else if (opcode == 3) { // mov
            std::cout << "mov " << reg_names[reg] << ", " << imm;
        } else {
            std::cout << "unknown I opcode: " << opcode;
        }
    }
    std::cout << std::endl;
}

// A mesma lógica, mas usando std::cout
void Decoder::print_instruction_bits(uint16_t instr) {
    int format = (instr >> 15) & 0x1;
    
    std::cout << format << " ";

    // Armazena a saída em um buffer para não imprimir bit a bit diretamente
    std::string bits_str;
    if (format == 0) {
        for (int i = 14; i >= 9; i--) bits_str += std::to_string((instr >> i) & 1);
        bits_str += " ";
        for (int i = 8; i >= 6; i--) bits_str += std::to_string((instr >> i) & 1);
        bits_str += " ";
        for (int i = 5; i >= 3; i--) bits_str += std::to_string((instr >> i) & 1);
        bits_str += " ";
        for (int i = 2; i >= 0; i--) bits_str += std::to_string((instr >> i) & 1);
    } else {
        for (int i = 14; i >= 13; i--) bits_str += std::to_string((instr >> i) & 1);
        bits_str += " ";
        for (int i = 12; i >= 10; i--) bits_str += std::to_string((instr >> i) & 1);
        bits_str += " ";
        for (int i = 9; i >= 0; i--) bits_str += std::to_string((instr >> i) & 1);
    }
    std::cout << bits_str << " | ";
}

// Versao moderna usando <filesystem>
std::string Decoder::find_bin_file() {
    for (const auto& entry : std::filesystem::directory_iterator(".")) {
        if (entry.is_regular_file() && entry.path().extension() == ".bin") {
            return entry.path().filename().string();
        }
    }
    return ""; // Retorna string vazia se não encontrar
}