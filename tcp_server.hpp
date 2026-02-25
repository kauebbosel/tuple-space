#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>     // winsock removido para compatibilidade com Linux
#include <unistd.h>
#include <errno.h>

#include "main.hpp"
#include <string>



class TcpServer {
public:
    // port: porta TCP a escutar (ex: 54321).
    TcpServer(TupleServer& ts, unsigned short port);
    ~TcpServer();

    // Bloqueia aceitando conexões até o processo ser encerrado.
    void run();

private:
    // Loop de sessão: roda em thread dedicada por cliente.
    void session(int client_sock);

    // Parse e execução de um comando de texto.
    // Retorna a string de resposta (com '\n' no final).
    std::string process_command(const std::string& line);

    // Lê bytes até '\n' (descartando '\r').
    // Retorna false se a conexão foi encerrada.
    bool read_line(int client_sock, std::string& out);

    TupleServer&   ts_;
    unsigned short port_;
    int server_fd_;  // socket de escuta, modificado para compatbilidade com linux
};