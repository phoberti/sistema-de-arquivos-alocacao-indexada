# Sistema de Arquivos com Alocação Indexada

Este projeto foi desenvolvido para a disciplina de **Sistemas Operacionais**, no curso de Ciência da Computação da UNIOESTE, sob orientação do professor **Marcio Seiji Oyamada**.

O trabalho consiste na especificação e implementação de um sistema de arquivos próprio, utilizando:

* Alocação indexada
* Gerenciamento de blocos livres por mapa de bits
* Estrutura hierárquica de diretórios



## 1. Arquitetura do Sistema

O sistema de arquivos é dividido em quatro regiões principais:

1. Boot Record
2. Mapa de Bits
3. Tabela de Entradas
4. Seção de Dados


- Boot Record | Mapa de Bits | Tabela de Entradas | Seção de Dados




## 2. Modelo de Alocação

O sistema utiliza **alocação indexada**, onde:

* Cada arquivo possui um bloco de índice.
* O bloco de índice armazena os endereços dos blocos de dados.
* Permite alocação não contígua.
* Evita fragmentação externa.

Para arquivos maiores:

* São utilizados blocos de índice indiretos.
* Implementa-se indexação multinível.



## 3. Gerenciamento de Espaço Livre

O controle de blocos livres é feito por um **mapa de bits**:

* 1 → bloco ocupado
* 0 → bloco livre

Cada bit representa um bloco do disco.



## 4. Estrutura de Diretórios

Todos os diretórios estão armazenados na Tabela de Entradas.

O diretório raiz:

* Está no início da tabela.
* Possui referência ao seu bloco inicial.
* Pode conter subdiretórios.
* A estrutura geral é organizada como uma árvore.



## 5. Boot Record

O Boot Record contém informações essenciais do sistema:

| Offset | Tamanho | Descrição                    |
| ------ | ------- | ---------------------------- |
| 0x00   | 2 bytes | Bytes por bloco              |
| 0x02   | 2 bytes | Blocos reservados            |
| 0x04   | 4 bytes | Blocos do Mapa de Bits       |
| 0x08   | 4 bytes | Blocos da Tabela de Entradas |
| 0x0C   | 4 bytes | Blocos da Seção de Dados     |
| 0x10   | 4 bytes | Total de blocos do sistema   |
| 0x14   | 4 bytes | Blocos do diretório raiz     |
| 0x18   | 4 bytes | Blocos para índices          |
| 0x1C   | 4 bytes | Quantidade de entradas       |



## 6. Tabela de Entradas

Cada entrada possui 32 bytes:

| Offset | Tamanho  | Descrição                               |
| ------ | -------- | --------------------------------------- |
| 0x00   | 1 byte   | Status (0xFF = removido)                |
| 0x01   | 12 bytes | Nome                                    |
| 0x0D   | 4 bytes  | Extensão                                |
| 0x11   | 1 byte   | Tipo (0x01 = Arquivo, 0x02 = Diretório) |
| 0x12   | 4 bytes  | Primeiro bloco de índice                |
| 0x16   | 4 bytes  | Tamanho em bytes                        |
| 0x1A   | 4 bytes  | Número de blocos utilizados             |



## 7. Manipulação de Arquivos

### Criar Arquivo

1. Verifica espaço disponível no mapa de bits.
2. Aloca bloco de índice.
3. Aloca blocos de dados.
4. Atualiza mapa de bits.
5. Atualiza tabela de entradas.



### Remover Arquivo

1. Marca blocos como livres no mapa de bits.
2. Marca entrada como removida (0xFF).
3. Remove referências ao arquivo.



### Ler Arquivo

1. Localiza entrada na tabela.
2. Acessa bloco de índice.
3. Lê blocos de dados correspondentes.



## 8. Conceitos Aplicados

* Estrutura física de sistemas de arquivos
* Alocação indexada
* Gerenciamento de espaço em disco
* Estrutura de diretórios em árvore
* Manipulação de metadados
* Controle de fragmentação



## 9. Referências

* OSDev Wiki – FAT
* OSDev Wiki – EXT2


