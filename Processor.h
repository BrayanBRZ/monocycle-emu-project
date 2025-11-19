#ifndef PROCESSOR_H
#define PROCESSOR_H

#include <vector>
#include <string>
#include <cstdint>
#include <ostream>

const int MEMORY_SIZE = 32768; // 64KB / 2 bytes por palavra = 32768 

class Processor
{
public:
    
    enum OutputMode // Enum para definicao do modo de saida
    {
        TRACE, // Imprime o estado do processador (PC, registradores)
        HUMAN  // Imprime a saida do programa simulado (syscalls de impressao)
    };

    Processor();                                               // Construtor para inicializar a CPU
    void configure(OutputMode mode, std::ostream *log_stream); // Metodo de configuracao do modo de saida
    void load_program(const std::string &filename);            // Metodo que carrega um arquivo .bin na memoria
    void run();                                                // Loop principal da simulacao

private:
    // --- Estado do Processador ---
    uint16_t pc; // Program Counter (aponta para o endereço da instrucao)
    std::vector<uint16_t> registers;
    std::vector<uint16_t> memory;
    bool running;

    // --- Estágios do Ciclo de Instrução ---
    void fetch();
    void decode();
    void execute();
    void memory_access();
    void write_back();

    OutputMode m_output_mode; // Modo de saida
    std::ostream *m_log_stream; // Ponteiro para o arquivo de log (pode ser nullptr)

    uint64_t m_cycle_count; // Contador de ciclos executados
    static const uint64_t CYCLE_LIMIT = 5000; // Limite de segurança
    
    // --- Dados da Instrução Decodificada (para passar entre os estágios) ---
    uint16_t current_instruction; // A instrução "bruta" lida da memória

    // Campos extraodos na decodificação
    uint16_t format; // Formato
    uint16_t opcode; // Codigo da Operacao
    uint16_t rd;     // Registrador de destino
    uint16_t rs1;    // Registrador R1
    uint16_t rs2;    // Registrador R2
    uint16_t imm;    // Valor imediato

    // --- Valores Intermediários (para passar entre os estágios) ---
    uint16_t alu_result;    // Resultado da ULA (fase de Execucao)
    uint16_t data_from_mem; // Dado lido da memoria (fase de Memoria)

    // --- Funções de Ajuda ---
    void handle_syscall();
    void print_state();
};

#endif // PROCESSOR_H