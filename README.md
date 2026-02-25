## README – Tuple Space (Linda-like)

### Visão geral

Este projeto implementa um **espaço de tuplas concorrente** (estilo Linda) em C++17, com:

- **`TupleServer`**: estrutura de dados thread-safe com operações:
  - **WR**: escrita não bloqueante
  - **RD**: leitura bloqueante não destrutiva (FIFO por chave)
  - **IN**: leitura bloqueante destrutiva (FIFO por chave)
  - **EX**: consome uma tupla de entrada, aplica um serviço e escreve o resultado em outra chave
- **Serviços padrão do `EX`**:
  - **1**: converte a string para **maiúsculas**
  - **2**: **inverte** a string
  - **3**: retorna o **tamanho** da string como texto
- **Servidor TCP (`linda_server`)**: expõe o `TupleServer` via socket TCP, com protocolo de texto simples.
- **Testes internos (`linda_tests`)**: exercitam diretamente o `TupleServer`.
- **Cliente de teste de rede (`tester_linda`)**: conecta via TCP ao servidor e faz uma bateria de comandos.

### Dependências

- **Compilador** C++17 (por exemplo, `g++`).
- **Sistema** Linux (usa sockets POSIX: `<sys/socket.h>`, `<arpa/inet.h>`, etc.).
- **Bibliotecas padrão**: threads, mutex, condition_variable, etc. (linkadas com `-lpthread`).

### Estrutura principal de arquivos

- **`main.hpp`** – declaração da classe `TupleServer`.
- **`tuplespace.cpp`** – implementação do `TupleServer` e dos serviços `EX`.
- **`tcp_server.hpp` / `tcp_server.cpp`** – implementação do servidor TCP que fala com clientes.
- **`main.cpp`** – ponto de entrada de `linda_server` (sobe o servidor TCP).
- **`tests.cpp`** – testes unitários do `TupleServer` (binário `linda_tests`).
- **`tester_linda.cpp`** – cliente TCP simples para testar o servidor pela rede.
- **`Makefile`** – regras de compilação para `linda_server` e `linda_tests`.

### Protocolo de texto (entre cliente e servidor)

Cada comando é enviado como **uma linha** terminada em `\n`. O servidor responde também com **uma linha**.

- **Escrever tupla**

  - Envia: `WR <chave> <valor>\n`  
  - Resposta: `OK\n`

- **Ler tupla (não destrutivo)**

  - Envia: `RD <chave>\n`  
  - Resposta: `OK <valor>\n`

- **Ler tupla (destrutivo)**

  - Envia: `IN <chave>\n`  
  - Resposta: `OK <valor>\n`

- **Executar serviço**

  - Envia: `EX <k_in> <k_out> <svc_id>\n`
  - Se o serviço existe (1, 2 ou 3):
    - Resposta imediata: `OK\n`
    - E depois é possível ler o resultado com `RD <k_out>\n`
  - Se o serviço **não existe**:
    - Resposta: `NO-SERVICE\n`
    - A tupla de entrada é consumida, mas nenhum resultado é escrito.

Em caso de comando inválido, o servidor responde `ERROR\n`.

---

## Como compilar

Na raiz do projeto (onde está o `Makefile`):

```bash
make
```

Isso gera:

- **`linda_server`** – servidor TCP.
- **`linda_tests`** – testes unitários do `TupleServer`.

Para limpar os binários:

```bash
make clean
```

### Compilar o cliente de teste de rede

O `Makefile` atual não gera automaticamente o `tester_linda`, então você pode compilá-lo manualmente:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 tester_linda.cpp -o tester_linda
```

---

## Como configurar a porta

O servidor lê a porta de um arquivo **`config.txt`** na mesma pasta:

- Se o arquivo **existe**, a **primeira linha** deve conter um número de porta válido (1–65535).
- Se o arquivo **não existe** ou a porta é inválida, o servidor usa a porta padrão **54321**.

Exemplo de `config.txt`:

```text
54321
```

---

## Como rodar o servidor

1. Certifique-se de ter compilado:

   ```bash
   make
   ```

2. (Opcional) Configure a porta em `config.txt` (ou use a padrão 54321).

3. Execute o servidor:

   ```bash
   ./linda_server
   ```

Você verá algo como:

- `Servidor Linda ouvindo na porta 54321`

O processo fica bloqueado aceitando conexões até você interromper com `Ctrl+C`.

---

## Como rodar os testes internos (sem rede)

Depois de `make`, execute:

```bash
./linda_tests
```

- O programa roda uma série de testes sobre `WR`, `RD`, `IN`, `EX` e cenários de concorrência.
- No final, deve imprimir:
  - **“Todos os testes passaram.”** se tudo estiver correto; ou
  - Um resumo com “Total de falhas: N” caso algo tenha falhado.

---

## Como rodar o cliente de teste de rede (`tester_linda`)

1. Compile o cliente (se ainda não fez):

   ```bash
   g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 tester_linda.cpp -o tester_linda
   ```

2. Em um terminal, suba o servidor:

   ```bash
   ./linda_server
   ```

3. Em outro terminal, rode o tester apontando para o **host** e **porta** corretos:

   ```bash
   ./tester_linda 127.0.0.1 54321
   ```

   (ajuste a porta se sua `config.txt` tiver outro valor)

4. A saída deve mostrar:

   - Mensagem de conexão: `Conectado a 127.0.0.1:54321`
   - Vários `[OK] ...` para:
     - `WR` / `RD`
     - `IN`
     - `EX` com serviços 1 e 2
     - `EX` com serviço inexistente (esperando `NO-SERVICE`)
   - E, ao final: **“Testes básicos concluídos.”**

---

## Dicas de depuração

- **Falha de conexão**:
  - Verifique se `./linda_server` está rodando.
  - Confirme se a porta no `config.txt` bate com a usada em `tester_linda`.
- **Travas ou bloqueios**:
  - Lembre que `RD`, `IN` e `EX` são bloqueantes; se não há tuplas para a chave, a chamada espera até algum `WR` escrever.
- **Erros de protocolo**:
  - Use ferramentas como `nc` (`netcat`) para enviar comandos manualmente e conferir as respostas do servidor.