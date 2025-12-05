# 🛡️ Sentinel OS Simulator

Simulador educacional de um Sistema Operacional desenvolvido em C, com recursos de **gerenciamento de processos, memória, sistema de arquivos, dispositivos de I/O, escalonamento, segurança e rede**.
Projeto voltado para fins acadêmicos e demonstração de conceitos fundamentais de Sistemas Operacionais.

---

## 🎯 Objetivo do Projeto

O **Sentinel OS Simulator** tem como objetivo simular, em ambiente de console, o funcionamento básico de um sistema operacional, permitindo ao usuário interagir com:

* Processos
* Gerenciamento de memória
* Sistema de arquivos
* Impressora (fila)
* Comunicação em rede
* Monitoramento de ameaças
* Análise comportamental

---

## ⚙️ Funcionalidades

### ✅ Gerenciamento de Processos

* Criar processo
* Listar processos ativos
* Encerrar processo
* Escalonamento simples por quantum

### ✅ Gerenciamento de Memória

* Alocação dinâmica de memória por processo
* Liberação automática ao encerrar processo
* Memória total simulada: **1024 unidades**

### ✅ Sistema de Arquivos (Cofre)

* Criar diretórios
* Criar arquivos
* Listar diretórios
* Ler arquivos
* Deletar arquivos/diretórios
* Enviar arquivos para impressão

Tudo funciona **em memória**, simulando uma árvore de diretórios.

### ✅ Dispositivos de Entrada e Saída

* Impressora com fila de impressão
* Simulação de envio de dados em rede

### ✅ Segurança

* Monitor de ameaças em tempo real
* Sistema de segurança comportamental com detecção de anomalias

---

## 🧠 Conceitos Simulados

* Escalonamento de processos
* Estados de processos (READY, RUNNING, BLOCKED, TERMINATED)
* Alocação e liberação de memória
* Estrutura de árvore para sistema de arquivos
* Fila circular para impressora
* Simulação de rede
* Análise de comportamento e segurança

---

## 🖥️ Requisitos

* Windows, Linux ou macOS
* Compilador **GCC/G++**
* Terminal com suporte a **UTF-8**

---

## 🛠️ Como Compilar

### ✅ No Windows (recomendado)

```bash
g++ simulador.cpp -o sentinel -finput-charset=UTF-8 -fexec-charset=UTF-8
```

Depois execute:

```bash
sentinel
```

---

### ✅ No Linux / macOS

```bash
gcc simulador.c -o sentinel
./sentinel
```

---

## 📋 Menu Principal do Sistema

Ao executar o programa, o seguinte menu será exibido:

```
1 - Mostrar processos
2 - Criar processo
3 - Encerrar processo
4 - Escalonador (rodar 1 quantum)
5 - Monitor de ameaças
6 - Segurança comportamental
7 - Sistema de arquivos / Cofre
8 - Processar impressora (imprimir próximo)
9 - Simular envio de rede
0 - Sair
```

---

## 🗂️ Menu do Sistema de Arquivos (Cofre)

```
1 - Criar diretório
2 - Listar diretório
3 - Criar arquivo
4 - Ler arquivo
5 - Deletar arquivo/diretório
6 - Enviar arquivo para impressora
```

### 📁 Exemplos de Caminhos

* Diretório:

```
/docs/projetos
```

* Arquivo:

```
/docs/arquivo.txt
```

---

## 🧪 Exemplo de Uso

1. Criar um processo com 100 unidades de memória
2. Criar o diretório `/docs`
3. Criar arquivo `/docs/texto.txt`
4. Ler o conteúdo do arquivo
5. Enviar o arquivo para a impressora
6. Processar a fila de impressão

---

## 🔒 Segurança

* O sistema simula comportamento do usuário
* Detecta possíveis anomalias
* Monitora tentativas de acesso suspeito
* Exibe alertas em tempo real

---

## 📚 Finalidade Acadêmica

Este projeto foi desenvolvido com finalidade **educacional**, sendo ideal para:

* Trabalhos acadêmicos
* Demonstrações de Sistemas Operacionais
* Estudos de escalonamento, memória e arquivos
* Simulação de segurança computacional

---

## 👨‍💻 Autores

Desenvolvido por:

* **Bruno Stuani**
* **Renan machado**
