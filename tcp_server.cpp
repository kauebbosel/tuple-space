#include "tcp_server.hpp"

#include <cerrno>
#include <cstring>   // Para strerror()
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <signal.h>  // Para SIGPIPE

using namespace std;

// ---------------------------------------------------------------------------
// Auxiliar: retorna a mensagem de erro do sistema (errno).
// No Linux, errno substitui o WSAGetLastError().
// ---------------------------------------------------------------------------
static string socket_error_msg(const char* prefix) {
    return string(prefix) + " (Erro: " + strerror(errno) + ")";
}

// ---------------------------------------------------------------------------
// Construtor: cria o socket de escuta e configura a porta.
// ---------------------------------------------------------------------------
TcpServer::TcpServer(TupleServer& ts, unsigned short port)
    : ts_(ts), port_(port), server_fd_(-1) {

    // No Linux, SIGPIPE encerra o processo se o cliente desconectar durante um send.
    // Ignoramos o sinal para tratar o erro via retorno da função send().
    signal(SIGPIPE, SIG_IGN);

    // socket() retorna um int; -1 indica erro.
    server_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0)
        throw runtime_error(socket_error_msg("socket()"));

    // SO_REUSEADDR evita o erro "Address already in use" ao reiniciar o servidor.
    int opt = 1;
    if (::setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        cerr << "[AVISO] setsockopt(SO_REUSEADDR) falhou." << endl;

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(port_);

    if (::bind(server_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0)
        throw runtime_error(socket_error_msg("bind()"));

    if (::listen(server_fd_, SOMAXCONN) < 0)
        throw runtime_error(socket_error_msg("listen()"));
}

// ---------------------------------------------------------------------------
// Destrutor: fecha o socket usando close().
// ---------------------------------------------------------------------------
TcpServer::~TcpServer() {
    if (server_fd_ != -1) {
        ::close(server_fd_); 
        server_fd_ = -1;
    }
}

// ---------------------------------------------------------------------------
// run(): loop principal de accept.
// ---------------------------------------------------------------------------
void TcpServer::run() {
    cout << "Servidor Linda ouvindo na porta " << port_ << endl;

    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr); // IMPORTANTE: socklen_t no Linux

        int client_sock = ::accept(
            server_fd_,
            reinterpret_cast<sockaddr*>(&client_addr),
            &client_len
        );

        if (client_sock < 0) {
            // Se o erro for interrupção de sistema, continuamos.
            if (errno == EINTR) continue;
            cerr << "[ERRO] accept(): " << strerror(errno) << endl;
            continue;
        }

        // Thread dedicada por cliente.
        thread([this, client_sock]() {
            session(client_sock);
            ::close(client_sock); // close() padrão POSIX
        }).detach();
    }
}

// ---------------------------------------------------------------------------
// read_line(): lê bytes até '\n', descartando '\r'.
// ---------------------------------------------------------------------------
bool TcpServer::read_line(int client_sock, string& out) {
    out.clear();
    char ch;
    while (true) {
        ssize_t n = ::recv(client_sock, &ch, 1, 0);
        if (n <= 0) return false; // 0 = fechado; -1 = erro
        if (ch == '\n') return true;
        if (ch != '\r') out += ch;
    }
}

// ---------------------------------------------------------------------------
// session(): loop de comunicação com o cliente.
// ---------------------------------------------------------------------------
void TcpServer::session(int client_sock) {
    string line;
    while (read_line(client_sock, line)) {
        if (line.empty()) continue;

        string response = process_command(line);

        const char* buf = response.data();
        size_t remaining = response.size();
        
        while (remaining > 0) {
            ssize_t sent = ::send(client_sock, buf, remaining, 0);
            if (sent <= 0) return; // Erro ou desconexão
            buf += sent;
            remaining -= sent;
        }
    }
}

// [O método process_command permanece o mesmo, pois é lógica pura de C++]
string TcpServer::process_command(const string& line) {
    istringstream iss(line);
    string cmd;
    if (!(iss >> cmd)) return "ERROR\n";

    if (cmd == "WR") {
        string key, value;
        if (!(iss >> key)) return "ERROR\n";
        getline(iss, value);
        if (!value.empty() && value.front() == ' ') value.erase(0, 1);
        ts_.write(move(key), move(value));
        return "OK\n";
    }
    if (cmd == "RD") {
        string key;
        if (!(iss >> key)) return "ERROR\n";
        return "OK " + ts_.rd(key) + "\n";
    }
    if (cmd == "IN") {
        string key;
        if (!(iss >> key)) return "ERROR\n";
        return "OK " + ts_.in(key) + "\n";
    }
    if (cmd == "EX") {
        string k_in, k_out;
        int svc_id;
        if (!(iss >> k_in >> k_out >> svc_id)) return "ERROR\n";
        return ts_.ex(k_in, k_out, svc_id) + "\n";
    }
    return "ERROR\n";
}