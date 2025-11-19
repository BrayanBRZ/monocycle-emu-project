#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include "Processor.h"

// Inicializacao
int main(int argc, char *argv[])
{
    if (argc < 2)
    { // Verifica se possui ao menos 2 argumentos
        std::cerr << "Uso: " << argv[0] << " <arquivo.bin> [--human] [--log nome_do_arquivo.txt]" << std::endl;
        return 1;
    }

    std::string filename;
    std::string logname;
    Processor::OutputMode mode = Processor::TRACE; // Padrao: mostrar o trace
    bool log_enabled = false;                      // Padrao: nao efetuar log

    // Analisa os argumentos da linha de comando
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--human")
        {
            mode = Processor::HUMAN;
        }
        else if (arg == "--log")
        {
            if (i + 1 < argc)
            {                                     // Verifica se existe argumento após --log
                std::string next_arg = argv[++i]; // avança para o argumento do log
                if (next_arg.size() >= 4 && next_arg.substr(next_arg.size() - 4) == ".txt")
                {
                    logname = next_arg;
                    log_enabled = true;
                }
                else
                {
                    std::cerr << "Erro: nome de arquivo de log invalido (esperado: *.txt)\n";
                    return 1;
                }
            }
            else
            {
                std::cerr << "Erro: esperado nome de arquivo apos --log\n";
                return 1;
            }
        }
        else
        {
            filename = arg;
        }
    }

    if (filename.empty())
    {
        std::cerr << "Erro: Nome do arquivo .bin nao especificado." << std::endl;
        return 1;
    }

    // Adiciona o caminho da pasta ao nome do arquivo
    const std::string binaries_path = "binaries/";
    std::string full_filename_path = binaries_path + filename;

    // Prepara o arquivo de log se necessario
    std::ofstream log_file_stream;
    if (log_enabled)
    {
        std::filesystem::create_directory("logs"); // Cria a pasta 'logs'

        std::string full_logname_path = "logs/" + logname;
        std::string base = logname;
        std::string extension;

        // Separa a base e a extensao
        size_t dot_pos = logname.rfind('.');
        if (dot_pos != std::string::npos)
        {
            base = logname.substr(0, dot_pos);
            extension = logname.substr(dot_pos);
        }

        // Modifica o caminho para que arquivos existentes nao sejam sobrescritos
        int suffix = 1;
        while (std::filesystem::exists(full_logname_path))
        {
            full_logname_path = "logs/" + base + "(" + std::to_string(suffix) + ")" + extension;
            ++suffix;
        }

        log_file_stream.open(full_logname_path);
        if (!log_file_stream)
        {
            std::cerr << "Erro: Nao foi possivel criar ou abrir " << full_logname_path << std::endl;
            return 1;
        }
    }

    Processor cpu;
    // Configura o processador com o modo e o ponteiro para o arquivo de log
    cpu.configure(mode, log_enabled ? &log_file_stream : nullptr);
    cpu.load_program(full_filename_path);
    cpu.run();

    // log_file_stream.close(); // opcional — será fechado automaticamente ao sair do escopo
    return 0;
}