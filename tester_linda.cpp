#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>

/**
 * Envia uma linha (cmd + '\n') e lê uma linha de resposta do socket.
 */
std::string send_command(int sock, const std::string &cmd) {
    std::string to_send = cmd + "\n";
    ssize_t total_sent = 0;

    // Garante que todo o comando seja enviado
    while (total_sent < static_cast<ssize_t>(to_send.size())) {
        ssize_t sent = ::send(sock, to_send.data() + total_sent, 
                             to_send.size() - total_sent, 0);
        if (sent <= 0) {
            throw std::runtime_error("Erro ao enviar comando ao servidor");
        }
        total_sent += sent;
    }

    // Lê a resposta caractere por caractere até encontrar '\n'
    std::string response;
    char ch;
    while (true) {
        ssize_t rec = ::recv(sock, &ch, 1, 0);
        if (rec <= 0) {
            throw std::runtime_error("Conexão encerrada pelo servidor");
        }
        if (ch == '\n') {
            break;
        }
        if (ch != '\r') {
            response.push_back(ch);
        }
    }
    return response;
}

/**
 * Verifica se a resposta começa com o prefixo esperado e exibe o status.
 */
void expect_prefix(const std::string &resp, const std::string &prefix, const std::string &context) {
    if (resp.compare(0, prefix.size(), prefix) != 0) {
        std::cerr << "[FALHA] " << context << " resposta inesperada: \"" << resp << "\"\n";
    } else {
        std::cout << "[OK] " << context << " resposta: \"" << resp << "\"\n";
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        std::cerr << "Uso: " << argv[0] << " <host> <porta>\n";
        std::cerr << "Exemplo: " << argv[0] << " 127.0.0.1 12345\n";
        return 1;
    }

    std::string host = argv[1];
    std::string port = argv[2];

    // Configuração para resolução de endereço
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo *result = nullptr;
    int ret = ::getaddrinfo(host.c_str(), port.c_str(), &hints, &result);
    if (ret != 0) {
        std::cerr << "getaddrinfo: " << gai_strerror(ret) << "\n";
        return 1;
    }

    // Tenta conectar aos endereços retornados
    int sock = -1;
    for (addrinfo *rp = result; rp != nullptr; rp = rp->ai_next) {
        sock = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (sock == -1) continue;

        if (::connect(sock, rp->ai_addr, rp->ai_addrlen) == 0) {
            break; // Conexão bem-sucedida
        }

        ::close(sock);
        sock = -1;
    }

    freeaddrinfo(result);

    if (sock == -1) {
        std::cerr << "Não foi possível conectar ao servidor\n";
        return 1;
    }

    try {
        std::cout << "Conectado a " << host << ":" << port << "\n\n";

        // 1) Teste básico de escrita (WR) e leitura (RD)
        {
            std::string cmd = "WR teste1 valor1";
            std::string resp = send_command(sock, cmd);
            expect_prefix(resp, "OK", "WR teste1");

            cmd = "RD teste1";
            resp = send_command(sock, cmd);
            expect_prefix(resp, "OK", "RD teste1");
            std::cout << " (RD teste1 retornou: \"" << resp << "\")\n";
        }

        // 2) Teste de remoção (IN)
        {
            std::string cmd = "IN teste1";
            std::string resp = send_command(sock, cmd);
            expect_prefix(resp, "OK", "IN teste1");
            std::cout << " (IN teste1 retornou: \"" << resp << "\")\n";
        }

        // 3) Teste de execução (EX) com svc_id = 1
        {
            send_command(sock, "WR in1 abcdef");
            expect_prefix(send_command(sock, "EX in1 out1 1"), "OK", "EX 1");
            
            std::string resp = send_command(sock, "RD out1");
            expect_prefix(resp, "OK", "RD out1 após EX 1");
            std::cout << " (RD out1 retornou: \"" << resp << "\")\n";
        }

        // 4) Teste de execução (EX) com svc_id = 2
        {
            send_command(sock, "WR in2 ghijkl");
            expect_prefix(send_command(sock, "EX in2 out2 2"), "OK", "EX 2");

            std::string resp = send_command(sock, "RD out2");
            expect_prefix(resp, "OK", "RD out2 após EX 2");
            std::cout << " (RD out2 retornou: \"" << resp << "\")\n";
        }

        // 5) Teste de execução (EX) com serviço inexistente
        {
            send_command(sock, "WR in3 xyz");
            std::string resp = send_command(sock, "EX in3 out3 99");
            expect_prefix(resp, "NO-SERVICE", "EX 99");
        }

        std::cout << "\nTestes básicos concluídos.\n";

    } catch (const std::exception &e) {
        std::cerr << "Erro: " << e.what() << "\n";
        ::close(sock);
        return 1;
    }

    ::close(sock);
    return 0;
}