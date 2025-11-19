#include <iostream>
#include <fstream>
#include <cstdio>
#include <sstream>
#include <iomanip>
#include "Processor.h"

Processor::Processor()
{
    pc = 0;
    running = true;
    m_output_mode = TRACE;  // Padrao
    m_log_stream = nullptr; // Sem log por padrao
    m_cycle_count = 0;
    registers.resize(8, 0); // 8 registradores de 16 bits (r0 a r7)
    memory.resize(MEMORY_SIZE, 0);
}

// Configuracao do modo de saida
void Processor::configure(OutputMode mode, std::ostream *log_stream)
{
    m_output_mode = mode;
    m_log_stream = log_stream;
}

// Carrega um arquivo .bin na memoria
void Processor::load_program(const std::string &filename)
{
    std::ifstream file(filename, std::ios::binary);
    if (!file)
    {
        std::cerr << "Erro: Nao foi possivel abrir o arquivo " << filename << std::endl;
        exit(1);
    }
    char buffer[2];
    int word_address = 0;
    // Lê 2 bytes de cada vez do arquivo
    while (word_address < MEMORY_SIZE && file.read(buffer, 2))
    {
        uint8_t byte1 = buffer[0];
        uint8_t byte2 = buffer[1];
        // Combina em Little-Endian e armazena na memória de palavras
        memory[word_address] = (byte2 << 8) | byte1;
        word_address++;
    }
    file.read(reinterpret_cast<char *>(memory.data()), MEMORY_SIZE);
}

// Loop principal da simulacao
void Processor::run()
{
    while (running)
    {

        m_cycle_count++;
        if (m_cycle_count > CYCLE_LIMIT)
        {
            const char *msg = "--- FIM DA SIMULACAO: LIMITE DE 5000 CICLOS ATINGIDO ---\n";
            if (m_log_stream)
                *m_log_stream << msg;

            std::cerr << msg; // Imprime o aviso de limite, independentemente do modo de saida
            running = false;
            continue;
        }

        print_state();
        fetch();
        decode();
        execute();
        memory_access();
        write_back();
        if (pc >= MEMORY_SIZE)
        {
            // Roteia a mensagem de fim
            const char *msg = "--- FIM DA SIMULACAO (PC fora dos limites da memoria) ---\n";
            if (m_log_stream)
                *m_log_stream << msg;
            if (m_output_mode == TRACE)
                std::cerr << msg;
            running = false;
        }
    }
}

// Busca a instrucao atual
void Processor::fetch()
{
    current_instruction = memory[pc];
    pc++;
}

// Decodifica as instrucao atual
void Processor::decode()
{
    format = (current_instruction >> 15) & 0x1;
    if (format == 0)
    {
        opcode = (current_instruction >> 9) & 0x3F;
        rd = (current_instruction >> 6) & 0x7;
        rs1 = (current_instruction >> 3) & 0x7;
        rs2 = current_instruction & 0x7;
    }
    else
    {
        opcode = (current_instruction >> 13) & 0x3;
        rd = (current_instruction >> 10) & 0x7;
        imm = current_instruction & 0x3FF;
    }
}

// Executa a instrucao conforme as regras definidas
void Processor::execute()
{
    alu_result = 0;

    if (format == 0) // Formato R
    {
        uint16_t val1 = registers[rs1];
        uint16_t val2 = registers[rs2];

        switch (opcode)
        {
        // Instrucoes de contas aritmeticas
        case 0: // add
            alu_result = val1 + val2;
            break;
        case 1: // sub
            alu_result = val1 - val2;
            break;
        case 2: // mul
            alu_result = val1 * val2;
            break;
        case 3: // div
            if (val2 == 0)
            {
                std::cerr << "AVISO: Tentativa de divisao por zero no endereco " << pc - 2 << std::endl;
                alu_result = 0;
            }
            else
            {
                alu_result = val1 / val2;
            }
            break;
        // Instrucoes de comparacoes
        case 4:
            alu_result = (val1 == val2);
            break; // cmp_equal
        case 5:
            alu_result = (val1 != val2);
            break; // cmp_neq
        case 6:
            alu_result = (val1 < val2);
            break; // cmp_less
        case 7:
            alu_result = (val1 > val2);
            break; // cmp_greater
        case 8:
            alu_result = (val1 <= val2);
            break; // cmp_less_eq
        case 9:
            alu_result = (val1 >= val2);
            break; // cmp_greater_eq
        // Instrucoes de logica
        case 10:
            alu_result = val1 & val2;
            break; // and
        case 11:
            alu_result = val1 | val2;
            break; // or
        case 12:
            alu_result = val1 ^ val2;
            break; // xor
        // Instrucoes de deslocamento
        case 13:
            alu_result = val1 << val2;
            break; // shl
        case 14:
            alu_result = val1 >> val2;
            break; // shr
        // Instrucoes de manipulacao de memoria
        case 15: // load
        case 16: // store
            alu_result = registers[rs1];
            break;
        // Instrucoes de chamada do sistema
        case 63:
            handle_syscall();
            break; // syscall
        }
    }
    else
    { // Formato I
        switch (opcode)
        {
        case 0: // jump
            pc = imm;
            break;
        case 1: // jump_cond
            if (registers[rd] != 0)
            {
                pc = imm;
            }
            break;
        case 3: // mov
            alu_result = imm;
            break;
        }
    }
}

void Processor::memory_access()
{
    if (format == 0)
    {
        if (opcode == 15)
        { // load
            data_from_mem = memory[alu_result];
        }
        else if (opcode == 16)
        { // store
            memory[alu_result] = registers[rs2];
        }
    }
}

void Processor::write_back()
{
    bool writes_to_reg = false;
    uint16_t data_to_write = alu_result;

    if (format == 0)
    { // Formato R
        switch (opcode)
        {
        case 0:  // add
        case 1:  // sub
        case 2:  // mul
        case 3:  // div
        case 4:  // cmp_equal
        case 5:  // cmp_neq
        case 6:  // cmp_less
        case 7:  // cmp_greater
        case 8:  // cmp_less_eq
        case 9:  // cmp_greater_eq
        case 10: // and
        case 11: // or
        case 12: // xor
        case 13: // shl
        case 14: // shr
            writes_to_reg = true;
            break;
        case 15: // load
            writes_to_reg = true;
            data_to_write = data_from_mem;
            break;
        }
    }
    else
    { // Formato I
        if (opcode == 3)
        { // mov
            writes_to_reg = true;
        }
    }

    if (writes_to_reg)
    {
        registers[rd] = data_to_write;
    }
}

void Processor::handle_syscall()
{
    uint16_t service = registers[0];
    switch (service)
    {
    case 0:
    { // Halt
        const char *msg = "--- FIM DA SIMULACAO (Syscall Halt) ---\n";
        if (m_log_stream)
            *m_log_stream << msg;
        if (m_output_mode == TRACE)
            std::cerr << msg;
        running = false;
        break;
    }
    case 1:
    { // Print String (para o formato antigo de 1 caractere por palavra)
        uint16_t word_addr = registers[1];
        std::stringstream ss_human;

        while (true)
        {
            // Lê a palavra inteira do endereço
            uint16_t word = memory[word_addr];

            // O caractere está no byte baixo. O byte alto é sempre 0.
            char character_byte = word & 0xFF;

            if (character_byte == '\0')
            {
                break; // Fim da string
            }

            ss_human << character_byte;
            word_addr++; // Avança para a próxima palavra
        }

        if (m_log_stream)
            *m_log_stream << "[SYSCALL OUT]: " << ss_human.str() << std::endl;
        if (m_output_mode == HUMAN)
            std::cout << ss_human.str();
        break;
    }
    case 2:
    { // Print Newline
        // If Logging
        if (m_log_stream)
        {
            *m_log_stream << "[SYSCALL OUT]: \\n"
                          << std::endl;
        }
        // Human Mode
        if (m_output_mode == HUMAN)
        {
            std::cout << '\n';
        }
        break;
    }
    case 3:
    { // Print Integer
        // If Logging
        if (m_log_stream)
        {
            *m_log_stream << "[SYSCALL OUT]: " << registers[1] << std::endl;
        }
        // Human Mode
        if (m_output_mode == HUMAN)
        {
            std::cout << registers[1];
        }
        break;
    }
    }
}

void Processor::print_state()
{
    // Usa um stringstream para construir a linha de trace uma vez
    std::stringstream ss_trace;
    ss_trace << "PC: " << std::setw(4) << std::setfill('0') << std::hex << pc << " | ";
    for (int i = 0; i < 8; ++i)
    {
        ss_trace << "R" << i << ": " << std::setw(4) << std::setfill('0') << std::hex << registers[i] << " ";
    }
    ss_trace << "\n";

    // Roteia a linha construida para os destinos corretos
    if (m_log_stream)
    {
        *m_log_stream << ss_trace.str();
    }
    if (m_output_mode == TRACE)
    {
        std::cerr << ss_trace.str();
    }
}