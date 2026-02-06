/*  
================================================================================  
                    SISTEMA DE ARQUIVOS - PEDRO HENRIQUE DE OLIVEIRA BERTI  
================================================================================  

Esse trabalho implementa um sistema de arquivos, desenvolvido por Pedro Henrique de Oliveira Berti  
para a matéria de Sistemas Operacionais no curso de Ciência da Computação da Unioeste.  

O sistema de arquivos utiliza a técnica de alocação indexada, onde cada arquivo possui um bloco  
de índices que armazena referências para seus blocos de dados.

Além disso, o gerenciamento de blocos livres é feito através de um mapa de bits, onde cada bit  
representa um bloco do sistema, indicando se está livre (0) ou ocupado (1).  

O sistema é dividido em quatro setores principais:  
1. Superbloco – Contém informações gerais do sistema de arquivos, como número total de blocos  
   e localização das estruturas de metadados.  
2. Mapa de Bits – Gerencia a alocação de blocos, indicando quais estão disponíveis ou ocupados.  
3. Tabela de Inodes – Substitui a Tabela de Entradas da especificação e armazena metadados  
   de arquivos e diretórios.  
4. Seção de Dados – Contém os blocos de dados onde os arquivos e diretórios são armazenados.  

O código fornece operações básicas para manipulação de arquivos e diretórios, incluindo:  
- Criação e formatação do disco virtual  
- Criação, remoção e listagem de arquivos  
- Criação e listagem de diretórios  
- Cópia de arquivos entre o sistema de arquivos e o sistema do host  

*TODAS AS MUDANÇAS EM RELAÇÃO A DOCUMENTAÇÃO ESTÃO DESCRITAS EM FORMA DE COMENTARIO DENTRO DO CÓDIGO
Para mais detalhes sobre desvios da especificação original, consulte a seção "COMENTÁRIOS ADICIONAIS" no final do código.  

================================================================================  
*/  
/*  
================================================================================  
                              MANUAL DO USUÁRIO  
================================================================================  

gcc filesystem.c -o mfs
./mfs

Este sistema de arquivos permite a criação e manipulação de arquivos e diretórios em um  
disco virtual. Abaixo estão as instruções para cada funcionalidade disponível no menu.  

--------------------------------------------------------------------------------  
1. Criar novo disco  
   - O usuário deve fornecer um nome para o arquivo do disco e o número de setores  
     que o disco virtual terá.  
   - Exemplo:  
     Nome do arquivo do disco: meu_disco.img  
     Número de setores: 1000    
   - Isso criará um disco chamado `meu_disco.img` com 1000 setores formatados.  

--------------------------------------------------------------------------------  
2. Copiar arquivo para o sistema de arquivos  
   - Permite copiar um arquivo do sistema operacional do host para o disco virtual.  
   - O usuário deve fornecer:  
     - Nome do disco virtual  
     - Caminho do arquivo origem (do sistema operacional)  
     - Nome do arquivo destino (dentro do disco virtual)  
   - Exemplo:  
     Nome do disco: meu_disco.img  
     Arquivo origem: documento.txt  
     Caminho destino: doc_no_disco.txt    
   - Isso armazenará `documento.txt` dentro do disco virtual como `doc_no_disco.txt`.  

--------------------------------------------------------------------------------  
3. Copiar arquivo do sistema de arquivos para o host  
   - Permite exportar um arquivo do disco virtual para o sistema operacional.  
   - O usuário deve fornecer:  
     - Nome do disco virtual  
     - Nome do arquivo dentro do sistema de arquivos  
     - Caminho de destino no sistema operacional  
   - Exemplo: 
     Nome do disco: meu_disco.img  
     Arquivo no sistema: doc_no_disco.txt  
     Caminho destino local: copia_doc.txt  
   - Isso salvará `doc_no_disco.txt` do disco virtual como `copia_doc.txt` no host.  

--------------------------------------------------------------------------------  
4. Listar arquivos armazenados no disco  
   - Exibe todos os arquivos armazenados dentro do disco virtual.  
   - O usuário deve fornecer o nome do disco virtual.  
   - Exemplo:  
     Nome do disco: meu_disco.img  
   - O sistema listará todos os arquivos armazenados no disco.  

--------------------------------------------------------------------------------  
5. Remover arquivo ou diretório  
   - Remove um arquivo ou diretório do sistema de arquivos.  
   - O usuário deve fornecer:  
     - Nome do disco virtual  
     - Nome do arquivo ou diretório a ser removido  
   - Exemplo:  
     Nome do disco: meu_disco.img  
     Arquivo a remover: doc_no_disco.txt  

--------------------------------------------------------------------------------  
6. Criar um diretório no sistema de arquivos  
   - Permite a criação de diretórios dentro do disco virtual.  
   - O usuário deve fornecer:  
     - Nome do disco virtual  
     - Nome do diretório a ser criado  
   - Exemplo:  
     Nome do disco: meu_disco.img  
     Nome do diretório: pasta_projetos  
   - Isso criará um diretório chamado `pasta_projetos` dentro do disco virtual.  

--------------------------------------------------------------------------------  
7. Listar diretórios armazenados no disco  
   - Exibe todos os diretórios armazenados dentro do disco virtual.  
   - O usuário deve fornecer o nome do disco virtual.  
   - Exemplo:  
     Nome do disco: meu_disco.img  
   - O sistema listará todos os diretórios dentro do disco.  

   obs: não ficar encerrando a execução com ctrl^c , em vez disso utilizar 
   a opção 8 do menu para ter certeza de não corromper a img

================================================================================  
*/

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h> // Controle de arquivos (ex: open, O_RDWR)
#include <unistd.h> // Chamadas de sistema POSIX (ex: read, write)
#include <string.h>
#include <time.h>
#include <stdint.h> // Tipos de dados inteiros com tamanho fixo (ex: uint32_t)
#include <sys/stat.h> // Operações de status de arquivos (ex: fstat)
#include <errno.h>  // Tratamento de erros (ex: perror)


#define SECTOR_SIZE        512  // Tamanho de um setor em bytes
#define MAGIC_NUMBER       0x46534653  // "FSFS" em hexadecimal (assinatura do sistema)
#define MAX_FILENAME       32   // Tamanho máximo do nome do arquivo
#define INODES_PER_SECTOR (SECTOR_SIZE / sizeof(struct inode))  // Inodes por setor


// ========================================================================
// MAGIC NUMBER
// OBS: Magic Number serve basicamente para validar que o arquivo aberto é realmente um disco formatado com este sistema.  
// percebi que em sistemas mais profissionais como ext4 ou NTFS ele é utilizado, então resolvi colocar no trabalho também
// - Serve para validar que o arquivo aberto é realmente um disco formatado com este sistema.  
// - Impede operações acidentais em arquivos comuns (ex: .jpg, .txt) que não são do sistema.  
// - Funciona como uma "assinatura" única que identifica o sistema de arquivos.  
// - Se ausente ou incorreto, o sistema rejeitará o disco, evitando corrupção de dados.  
// ========================================================================


// ========================================================================
// DESVIO DA ESPECIFICAÇÃO:
//
// A especificação definia um "Boot Record" com campos específicos, mas aqui
// usei um superbloco sem campos como "bytes por bloco" ou 
// "blocos reservados" por motivos de simplificação de código.
// ========================================================================

struct superblock {
    uint32_t magic;                 // Número mágico para identificação
    uint32_t sector_count;          // Número total de setores no disco
    uint32_t inode_table_start;     // Setor inicial da tabela de inodes
    uint32_t inode_table_sectors;   // Número de setores da tabela de inodes
    uint32_t bitmap_start;          // Setor inicial do bitmap
    uint32_t bitmap_sectors;        // Número de setores do bitmap
    uint32_t data_start;            // Setor inicial da área de dados
    uint32_t data_blocks;           // Número de blocos de dados disponíveis
};

// ========================================================================
// DESVIO DA ESPECIFICAÇÃO:
// A especificação definia entradas de 32 bytes com campos específicos:
// - Status (1 byte)
// - Nome (12 bytes) + Extensão (4 bytes)
// - Tipo (1 byte)
// - Primeiro bloco de índice (4 bytes)
// - Tamanho (4 bytes)
// - Blocos usados (4 bytes)
// 
//  Por motivos de simplificação de código, resolvi optar por usar inodes com campos diferentes:
// - Sem separação entre nome e extensão
// - Sem campo de status explícito (usa is_used)
// - Campos de timestamp não especificados
// ========================================================================

struct inode {
    uint32_t is_used;       // 0 = livre, 1 = ocupado (substitui o status da especificação)
    uint32_t is_dir;        // 0 = arquivo, 1 = diretório (substitui o tipo da especificação)
    char filename[MAX_FILENAME]; // Nome do arquivo (sem separação de extensão)
    uint32_t size;          // Tamanho do arquivo em bytes
    uint32_t index_block;   // Bloco de índice (equivalente ao "primeiro bloco de índice")
    time_t created;         // Timestamp de criação (não especificado)
    time_t modified;        // Timestamp de modificação (não especificado)
};

// Protótipos (garantir que todas as funções estão sendo declaradas antes de serem chamadas) caso eu fosse adcionar alguma coisa dps do main
void format_disk(const char *diskfile, uint32_t sectors);
void copy_to_fs(const char *diskfile, const char *src, const char *dest);
void copy_from_fs(const char *diskfile, const char *src, const char *dest);
void list_files(const char *diskfile);
void remove_file(const char *diskfile, const char *filename);
int find_free_inode(int fd, struct superblock *sb);
int find_free_blocks(int fd, struct superblock *sb, uint32_t needed);
void update_bitmap(int fd, struct superblock *sb, uint32_t block, int value);
void add_directory(const char *diskfile, const char *dirname);
void list_directories(const char *diskfile);

// ================================== IMPLEMENTAÇÕES ==================================

// Função para formatar um novo disco com o sistema de arquivos
// Parâmetros:
// - diskfile: Nome do arquivo que representará o disco
// - sectors: Número total de setores do disco
void format_disk(const char *diskfile, uint32_t sectors) {
    // Abre o arquivo do disco com permissões:
    // - O_RDWR: Leitura/escrita
    // - O_CREAT: Cria se não existir
    // - O_TRUNC: Apaga conteúdo se já existir
    // - 0666: Permissões de leitura/escrita para todos
    int fd = open(diskfile, O_RDWR | O_CREAT | O_TRUNC, 0666);
    
    // Verifica se houve erro na abertura do arquivo
    if (fd < 0) {
        perror("Erro ao criar disco"); // Exibe erro detalhado
        return;
    }

    // Define o tamanho total do arquivo para ocupar 'sectors' setores
    // Cada setor tem SECTOR_SIZE bytes (512)
    ftruncate(fd, sectors * SECTOR_SIZE);

    // ================================================================
    // Cálculo de espaço para metadados
    // ================================================================
    // Calcula setores para tabela de inodes (10% do disco, mínimo 1 setor)
    uint32_t inode_sectors = (sectors * 0.1) < 1 ? 1 : (uint32_t)(sectors * 0.1);

    // Calcula tamanho do bitmap em bytes:
    // - Total de blocos = sectors - 1 (Boot Record) - inode_sectors
    // - (blocos + 7) / 8: converte bits para bytes arredondando para cima
    uint32_t bitmap_size = (sectors - 1 - inode_sectors + 7) / 8;

    // Converte o tamanho do bitmap para setores:
    // - (bytes + SECTOR_SIZE - 1) / SECTOR_SIZE: arredondamento para cima
    uint32_t bitmap_sectors = (bitmap_size + SECTOR_SIZE - 1) / SECTOR_SIZE;

    // ================================================================
    // DESVIO DA ESPECIFICAÇÃO: 
    // Na especificação tinha o boot record, aqui usei um superbloco simplificado(já explicado anteriormente no código)
    // ================================================================
    struct superblock sb = {
        .magic = MAGIC_NUMBER,          
        .sector_count = sectors,        // Total de setores do disco
        .inode_table_start = 1,         // Setor inicial da tabela de inodes
        .inode_table_sectors = inode_sectors, // Setores usados por inodes
        .bitmap_start = 1 + inode_sectors, // Setor inicial do bitmap
        .bitmap_sectors = bitmap_sectors, // Setores usados pelo bitmap
        .data_start = 1 + inode_sectors + bitmap_sectors, // Início dos dados
        .data_blocks = sectors - (1 + inode_sectors + bitmap_sectors) // Blocos de dados livres
    };

    // Escreve o superbloco no setor 0 do disco
    if (write(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        perror("Erro ao escrever superbloco"); // Falha na escrita
        close(fd); // Fecha o arquivo
        return;
    }

    // ================================================================
    // Inicialização da tabela de inodes
    // ================================================================
    struct inode empty_inode = {0}; // Cria um inode vazio (todos campos zerados)
    
    // Posiciona o cursor no início da área de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE, SEEK_SET);

    // Preenche toda a tabela de inodes com entradas vazias
    for(int i = 0; i < INODES_PER_SECTOR * sb.inode_table_sectors; i++) {
        // Escreve um inode vazio em cada posição
        if (write(fd, &empty_inode, sizeof(empty_inode)) != sizeof(empty_inode)) {
            perror("Erro ao inicializar inodes"); // Falha na escrita
            close(fd);
            return;
        }
    }

    // ================================================================
    // DESVIO DA ESPECIFICAÇÃO:
    // O bitmap deveria usar 1 bit por bloco, mas aqui usei 1 byte por bloco
    // ================================================================
    uint8_t zero = 0; // Valor para marcar bloco livre
    
    // Posiciona o cursor no início do bitmap
    lseek(fd, sb.bitmap_start * SECTOR_SIZE, SEEK_SET);

    // Preenche todo o bitmap com zeros (todos blocos marcados como livres)
    for(int i = 0; i < sb.bitmap_sectors * SECTOR_SIZE; i++) {
        if (write(fd, &zero, 1) != 1) { // Escreve um byte 0
            perror("Erro ao inicializar bitmap");
            close(fd);
            return;
        }
    }

    // Fecha o arquivo do disco
    close(fd); 
}

int find_free_inode(int fd, struct superblock *sb) {
    // Declara um inode temporário para armazenar dados lidos do disco
    struct inode node;

    // Posiciona o cursor no início da tabela de inodes:
    // - sb->inode_table_start: setor inicial da tabela (definido no superbloco)
    // - SECTOR_SIZE: tamanho do setor (512 bytes)
    // - Multiplica setor inicial por tamanho do setor para obter offset em bytes
    // DESVIO: Na especificação, a tabela de entradas começava após o Boot Record e Mapa de Bits, 
    // mas aqui é determinado pelo superbloco simplificado
    lseek(fd, sb->inode_table_start * SECTOR_SIZE, SEEK_SET);

    // Percorre todos os inodes possíveis na tabela:
    // - INODES_PER_SECTOR: número de inodes por setor (512 / tamanho do inode)
    // - sb->inode_table_sectors: quantidade de setores reservados para inodes
    // DESVIO: A especificação define entradas de 32 bytes, mas aqui o cálculo usa sizeof(struct inode),
    // que tem tamanho diferente (provavelmente maior devido aos campos extras)
    for(int i = 0; i < INODES_PER_SECTOR * sb->inode_table_sectors; i++) {

        // Lê um inode do disco para memória:
        // - fd: descritor do arquivo do disco
        // - &node: endereço da struct inode temporária
        // - sizeof(node): tamanho total da estrutura inode
        // DESVIO: Na especificação as entradas têm tamanho fixo de 32 bytes, mas aqui usa
        // o tamanho da struct inode que é diferente 
        if (read(fd, &node, sizeof(node)) != sizeof(node)) {
            // Exibe erro detalhado se a leitura falhar
            perror("Erro ao ler inode");
            // Retorna -1 para indicar falha
            return -1;
        }

        // Verifica se o inode está livre:
        // - node.is_used: 0 = livre, 1 = ocupado
        // DESVIO: Na especificação o campo "status" era de 1 byte (0xFF = removido), 
        // mas aqui usa um uint32_t (4 bytes) com valores 0/1
        if(!node.is_used) 
            // Retorna o índice do inode livre encontrado
            return i;
    }

    // Retorna -1 se nenhum inode livre foi encontrado
    return -1;
}

int find_free_blocks(int fd, struct superblock *sb, uint32_t needed) {
    // Declaração de variáveis:
    // - bitmap: armazena 1 byte (8 bits) lido do mapa de bits
    // - consecutive: contador de blocos livres consecutivos
    // - start: armazena o índice inicial de uma sequência de blocos livres
    uint8_t bitmap;
    int consecutive = 0;
    int start = -1;

    // Posiciona o cursor no início do mapa de bits:
    // - sb->bitmap_start: setor inicial do bitmap (do superbloco)
    // - SECTOR_SIZE: tamanho do setor (512 bytes)
    off_t initial_pos = lseek(fd, sb->bitmap_start * SECTOR_SIZE, SEEK_SET);
    
    // Itera por todos os blocos de dados disponíveis:
    // - sb->data_blocks: número total de blocos de dados (do superbloco)
    for (uint32_t i = 0; i < sb->data_blocks; i++) {
        // Calcula posição do byte e bit correspondente ao bloco i:
        uint32_t byte_offset = i / 8;
        uint8_t bit = i % 8;
        
        // Lê um novo byte do bitmap a cada 8 blocos:
        if (bit == 0) {
            lseek(fd, initial_pos + byte_offset, SEEK_SET);
            if (read(fd, &bitmap, 1) != 1) {
                perror("Erro ao ler bitmap");
                return -1;
            }
        }
        
        // Verifica se o bit correspondente ao bloco está livre (bit = 0):
        if (!(bitmap & (1 << bit))) {
            if (start == -1) start = i; // Marca início da sequência
            consecutive++;
            
            // Se encontrou blocos suficientes:
            if (consecutive == needed) {
                // Verifica se a sequência está dentro dos limites
                // DESVIO: Esta verificação seria redundante se o loop for até data_blocks
                if (start + needed > sb->data_blocks) {
                    consecutive = 0;
                    start = -1;
                    continue;
                }
                return start; // Retorna o primeiro bloco da sequência
            }
        } else {
            // Reset contadores se encontrar bloco ocupado
            consecutive = 0;
            start = -1;
        }
    }
    return -1; // Nenhuma sequência adequada encontrada
}

void update_bitmap(int fd, struct superblock *sb, uint32_t block, int value) {
    // Verifica se o bloco está dentro dos limites do disco
    if (block >= sb->data_blocks) {
        printf("Erro: Bloco %u fora dos limites!\n", block);
        return;
    }

    // Posiciona o cursor no byte correto do bitmap:
    // - sb->bitmap_start * SECTOR_SIZE: offset inicial do bitmap em bytes
    // - block / 8: calcula qual byte contém o bit do bloco (8 blocos por byte)
    lseek(fd, sb->bitmap_start * SECTOR_SIZE + (block / 8), SEEK_SET);

    // Lê o byte atual do bitmap
    uint8_t bitmap;
    if (read(fd, &bitmap, 1) != 1) {
        perror("Erro ao atualizar bitmap"); // Exibe erro se a leitura falhar
        return;
    }
    
    // Atualiza o bit correspondente ao bloco:
    // - value = 1: marca o bit como ocupado (bitwise OR)
    // - value = 0: marca o bit como livre (bitwise AND com a negação)
    // DESVIO: A especificação não detalha operações de atualização, mas a lógica está correta
    if(value) 
        bitmap |= (1 << (block % 8)); // Seta o bit para 1
    else 
        bitmap &= ~(1 << (block % 8)); // Seta o bit para 0
    
    // Reposiciona o cursor para escrever o byte modificado
    lseek(fd, sb->bitmap_start * SECTOR_SIZE + (block / 8), SEEK_SET);
    
    // Escreve o byte atualizado de volta no bitmap
    if (write(fd, &bitmap, 1) != 1) {
        perror("Erro ao escrever bitmap"); // Exibe erro se a escrita falhar
    }
}

void copy_to_fs(const char *diskfile, const char *src, const char *dest) {
    // Abre o arquivo do disco em modo leitura/escrita
    int fd = open(diskfile, O_RDWR);
    
    // Verifica se a abertura do disco foi bem sucedida
    if (fd < 0) {
        perror("Erro ao abrir disco"); // Exibe erro do sistema
        return;
    }

    // Declara estrutura para armazenar o superbloco
    struct superblock sb;
    
    // Lê o superbloco do disco para memória
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        printf("Disco inválido ou corrompido!\n");
        close(fd);
        return;
    }

    // Declara estrutura temporária para verificação de inodes
    struct inode node;
    
    // Posiciona o cursor no início da tabela de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE, SEEK_SET);
    
    // Itera por todos os inodes disponíveis
    for(int i = 0; i < INODES_PER_SECTOR * sb.inode_table_sectors; i++) {
        // Lê um inode do disco
        if (read(fd, &node, sizeof(node)) != sizeof(node)) {
            printf("Erro ao verificar inodes existentes\n");
            close(fd);
            return;
        }
        
        // Verifica colisão de nomes
        if(node.is_used && strcmp(node.filename, dest) == 0) {
            printf("Erro: Arquivo já existe!\n");
            close(fd);
            return;
        }
    }

    // Abre o arquivo de origem no sistema de arquivos do host
    int src_fd = open(src, O_RDONLY);
    
    // Verifica se o arquivo de origem existe
    if(src_fd < 0) {
        perror("Erro ao abrir arquivo de origem");
        close(fd);
        return;
    }

    // Estrutura para obter metadados do arquivo fonte
    struct stat st;
    
    // Obtém estatísticas do arquivo fonte
    fstat(src_fd, &st);
    
    // Armazena tamanho total do arquivo
    uint32_t file_size = st.st_size;
    
    // Calcula blocos necessários (arredondamento para cima)
    uint32_t blocks_needed = (file_size + SECTOR_SIZE - 1) / SECTOR_SIZE;
    
    // Calcula capacidade máxima de blocos por índice (128 se SECTOR_SIZE=512)
    uint32_t max_blocks = SECTOR_SIZE / sizeof(uint32_t);

    // Verifica limite de tamanho
    if(blocks_needed > max_blocks) {
        printf("Erro: Arquivo muito grande (máximo %u blocos)!\n", max_blocks);
        close(fd);
        close(src_fd);
        return;
    }

    // Busca inode livre na tabela
    int inode_idx = find_free_inode(fd, &sb);
    
    // Verifica disponibilidade de inodes
    if(inode_idx < 0) {
        printf("Sem espaço para inode!\n");
        close(fd);
        close(src_fd);
        return;
    }

    // Aloca bloco para tabela de índices
    int index_block = find_free_blocks(fd, &sb, 1);
    
    // Verifica disponibilidade de blocos de índice
    if(index_block < 0) {
        printf("Sem espaço para bloco de índice!\n");
        close(fd);
        close(src_fd);
        return;
    }
    
    // Atualiza bitmap para marcar bloco de índice como usado
    update_bitmap(fd, &sb, index_block, 1);

    // Aloca blocos de dados contíguos
    int data_blocks = find_free_blocks(fd, &sb, blocks_needed);
    
    // Verifica disponibilidade de blocos de dados
    if(data_blocks < 0) {
        printf("Sem espaço para dados!\n");
        update_bitmap(fd, &sb, index_block, 0); // Rollback do bloco de índice
        close(fd);
        close(src_fd);
        return;
    }

    // Verificação redundante de limites
    if (data_blocks + blocks_needed > sb.data_blocks) {
        printf("Erro: Blocos excedem capacidade!\n");
        update_bitmap(fd, &sb, index_block, 0);
        close(fd);
        close(src_fd);
        return;
    }

    // Aloca memória para tabela de índices
    uint32_t *index_table = malloc(blocks_needed * sizeof(uint32_t));
    
    // Preenche tabela com números dos blocos alocados
    for(int i = 0; i < blocks_needed; i++) {
        index_table[i] = data_blocks + i;
        update_bitmap(fd, &sb, data_blocks + i, 1); // Marca cada bloco de dados
    }

    // Posiciona no bloco de índice para escrita
    lseek(fd, sb.data_start * SECTOR_SIZE + (index_block * SECTOR_SIZE), SEEK_SET);
    
    // Escreve tabela de índices no disco
    if (write(fd, index_table, blocks_needed * sizeof(uint32_t)) != (ssize_t)(blocks_needed * sizeof(uint32_t))) {
        perror("Erro ao escrever índice");
        free(index_table);
        close(fd);
        close(src_fd);
        return;
    }

    // Cria novo inode na memória
    struct inode new_inode = {
        .is_used = 1,       // Marca como ocupado
        .is_dir = 0,        // Define como arquivo regular
        .size = file_size,  // Tamanho em bytes
        .index_block = index_block, // Bloco de índice associado
        .created = time(NULL), // Timestamp não especificado
        .modified = time(NULL) // Timestamp não especificado
    };
    
    // Copia nome do arquivo para o inode
    strncpy(new_inode.filename, dest, MAX_FILENAME);
    new_inode.filename[MAX_FILENAME - 1] = '\0'; // Garante terminação nula

    // Posiciona no local correto da tabela de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE + (inode_idx * sizeof(struct inode)), SEEK_SET);
    
    // Escreve o inode no disco
    if (write(fd, &new_inode, sizeof(new_inode)) != sizeof(new_inode)) {
        perror("Erro ao escrever inode");
        free(index_table);
        close(fd);
        close(src_fd);
        return;
    }

    // Buffer para transferência de dados
    uint8_t buffer[SECTOR_SIZE];
    
    // Posiciona no primeiro bloco de dados
    lseek(fd, sb.data_start * SECTOR_SIZE + (data_blocks * SECTOR_SIZE), SEEK_SET);
    
    // Loop de cópia dos dados
    for(int i = 0; i < blocks_needed; i++) {
        // Lê dados do arquivo fonte
        int read_bytes = read(src_fd, buffer, SECTOR_SIZE);
        
        // Trata erro de leitura
        if (read_bytes < 0) {
            perror("Erro ao ler arquivo de origem");
            break;
        }
        
        // Preenche parcialmente o último bloco com zeros
        if (read_bytes < SECTOR_SIZE) {
            memset(buffer + read_bytes, 0, SECTOR_SIZE - read_bytes);
        }
        
        // Escreve bloco completo no disco
        if (write(fd, buffer, SECTOR_SIZE) != SECTOR_SIZE) {
            perror("Erro ao escrever bloco");
            break;
        }
    }

    // Libera memória da tabela de índices
    free(index_table);
    
    // Fecha arquivo fonte
    close(src_fd);
    
    // Fecha arquivo do disco
    close(fd);
    
    // Mensagem de conclusão
    printf("Arquivo copiado com sucesso!\n");
}

void copy_from_fs(const char *diskfile, const char *src, const char *dest) {
    // Abre o arquivo do disco em modo leitura/escrita
    int fd = open(diskfile, O_RDWR);
    if (fd < 0) {
        perror("Erro ao abrir disco"); // Exibe erro do sistema se falhar
        return;
    }

    // Lê o superbloco para validar o disco
    struct superblock sb;
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        printf("Disco inválido ou corrompido!\n");
        close(fd);
        return;
    }

    // Procura o arquivo na tabela de inodes
    struct inode node;
    int found = 0;
    lseek(fd, sb.inode_table_start * SECTOR_SIZE, SEEK_SET); // Posiciona no início dos inodes
    for(int i = 0; i < INODES_PER_SECTOR * sb.inode_table_sectors; i++) {
        if (read(fd, &node, sizeof(node)) != sizeof(node)) {
            printf("Erro ao buscar arquivo\n"); // Erro de leitura do inode
            close(fd);
            return;
        }
        // Comparação por nome completo
        if(node.is_used && strcmp(node.filename, src) == 0) {
            found = 1;
            break;
        }
    }

    if(!found) {
        printf("Arquivo não encontrado!\n");
        close(fd);
        return;
    }

    // Verifica se é um diretório
    //  usa 1 byte para tipo (0x01=arquivo, 0x02=diretório)
    if (node.is_dir) {
        printf("Erro: É um diretório!\n");
        close(fd);
        return;
    }

    // Cria/abre o arquivo de destino no sistema local
    int dest_fd = open(dest, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if(dest_fd < 0) {
        perror("Erro ao criar arquivo");
        close(fd);
        return;
    }

    // Calcula blocos necessários e aloca memória para a tabela de índices
    uint32_t blocks_needed = (node.size + SECTOR_SIZE - 1) / SECTOR_SIZE;
    uint32_t *index_table = malloc(blocks_needed * sizeof(uint32_t));
    
    // Lê a tabela de índices do bloco reservado
    lseek(fd, sb.data_start * SECTOR_SIZE + (node.index_block * SECTOR_SIZE), SEEK_SET);
    if (read(fd, index_table, blocks_needed * sizeof(uint32_t)) != (ssize_t)(blocks_needed * sizeof(uint32_t))) {
        perror("Erro ao ler índice");
        free(index_table);
        close(fd);
        close(dest_fd);
        return;
    }

    // Valida integridade dos blocos de dados
    for (int i = 0; i < blocks_needed; i++) {
        if (index_table[i] >= sb.data_blocks) { // Verifica se o bloco é válido
            printf("Erro: Bloco %u inválido!\n", index_table[i]);
            free(index_table);
            close(fd);
            close(dest_fd);
            return;
        }
    }

    // Copia dados bloco por bloco
    uint8_t buffer[SECTOR_SIZE];
    uint32_t remaining = node.size; // Controla bytes restantes a serem escritos
    for(int i = 0; i < blocks_needed; i++) {
        lseek(fd, sb.data_start * SECTOR_SIZE + (index_table[i] * SECTOR_SIZE), SEEK_SET); // Posiciona no bloco de dados
        ssize_t read_bytes = read(fd, buffer, SECTOR_SIZE); // Lê bloco inteiro
        
        // Verifica leitura completa do bloco
        if (read_bytes != SECTOR_SIZE) {
            printf("Erro ao ler bloco %d (esperado: %d, lido: %zd)\n", i, SECTOR_SIZE, read_bytes);
            break;
        }
        
        // Determina quantos bytes escrever (último bloco pode ser parcial)
        int write_bytes = (remaining < SECTOR_SIZE) ? remaining : SECTOR_SIZE;
        if (write(dest_fd, buffer, write_bytes) != write_bytes) { // Escreve no arquivo destino
            perror("Erro ao escrever dados");
            break;
        }
        remaining -= write_bytes; // Atualiza bytes restantes
    }

    // Libera recursos
    free(index_table);
    close(dest_fd);
    close(fd);
    printf("Arquivo exportado com sucesso!\n");
}

void list_files(const char *diskfile) {
    // Abre o arquivo do disco em modo somente leitura
    int fd = open(diskfile, O_RDONLY);
    if (fd < 0) {
        perror("Erro ao abrir disco"); // Exibe erro do sistema se falhar
        return;
    }

    // Lê o superbloco para validar o disco
    struct superblock sb;
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        printf("Disco inválido ou corrompido!\n");
        close(fd);
        return;
    }

    printf("\nConteúdo do disco:\n");
    
    // Declara estrutura para ler inodes
    struct inode node;
    
    // Posiciona o cursor no início da tabela de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE, SEEK_SET);
    
    // Itera por todos os inodes disponíveis
    for(int i = 0; i < INODES_PER_SECTOR * sb.inode_table_sectors; i++) {
        // Lê um inode do disco
        if (read(fd, &node, sizeof(node)) != sizeof(node)) {
            printf("Erro ao ler inode\n"); // Erro de leitura
            break;
        }
        
        // Verifica se o inode está em uso
        if(node.is_used) {
            // Verifica se é diretório
            if(node.is_dir) {
                // Imprime entrada de diretório
                printf("[DIR] %-32s Criação: %s", node.filename, ctime(&node.created));
            } else {
                // Imprime entrada de arquivo
                printf("%-32s %8u bytes  Modificado: %s", node.filename, node.size, ctime(&node.modified));
            }
        }
    }
    
    // Fecha o arquivo do disco
    close(fd);
}

void remove_file(const char *diskfile, const char *filename) {
    // Abre o arquivo que representa o disco em modo leitura/escrita (O_RDWR)
    int fd = open(diskfile, O_RDWR);
    
    // Se não conseguiu abrir o arquivo, imprime erro e retorna
    if (fd < 0) {
        perror("Erro ao abrir disco");
        return;
    }

    // Declaração de um superbloco para armazenar os metadados do sistema de arquivos
    struct superblock sb;

    // Lê o superbloco do disco para validar se o arquivo representa um disco válido
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        printf("Disco inválido ou corrompido!\n");
        close(fd);
        return;
    }

    // Declara um inode para armazenar informações do arquivo buscado
    struct inode node;
    
    // Variável que armazenará o índice do inode encontrado (-1 significa "não encontrado")
    int found_idx = -1;

    // Posiciona o ponteiro do arquivo no início da tabela de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE, SEEK_SET);

    // Percorre todos os inodes na tabela para procurar pelo arquivo
    for(int i = 0; i < INODES_PER_SECTOR * sb.inode_table_sectors; i++) {
        // Lê um inode do disco
        if (read(fd, &node, sizeof(node)) != sizeof(node)) {
            printf("Erro ao buscar arquivo\n");
            close(fd);
            return;
        }

        // Se o inode está em uso e o nome do arquivo é o mesmo procurado, salva o índice e sai do loop
        if(node.is_used && strcmp(node.filename, filename) == 0) {
            found_idx = i;
            break;
        }
    }

    // Se não encontrou o arquivo, imprime mensagem de erro e sai
    if(found_idx == -1) {
        printf("Arquivo/Diretório não encontrado!\n");
        close(fd);
        return;
    }

    // Verifica se o inode encontrado representa um arquivo (e não um diretório)
    if (!node.is_dir) {
        // Calcula a quantidade de blocos necessários para armazenar o arquivo
        uint32_t blocks_needed = (node.size + SECTOR_SIZE - 1) / SECTOR_SIZE;

        // Aloca memória para armazenar a tabela de índices do arquivo
        uint32_t *index_table = malloc(blocks_needed * sizeof(uint32_t));

        // Posiciona o ponteiro do arquivo para ler a tabela de índices do arquivo
        lseek(fd, sb.data_start * SECTOR_SIZE + (node.index_block * SECTOR_SIZE), SEEK_SET);

        // Lê os blocos de índice do arquivo
        if (read(fd, index_table, blocks_needed * sizeof(uint32_t)) != (ssize_t)(blocks_needed * sizeof(uint32_t))) {
            perror("Erro ao ler índice para remoção");
            free(index_table);
            close(fd);
            return;
        }

        // Marca o bloco de índice do arquivo como livre no bitmap
        update_bitmap(fd, &sb, node.index_block, 0);

        // Percorre todos os blocos de dados alocados pelo arquivo e os marca como livres no bitmap
        for(int i = 0; i < blocks_needed; i++) {
            update_bitmap(fd, &sb, index_table[i], 0);
        }

        // Libera a memória alocada para a tabela de índices
        free(index_table);
    }

    // Cria um inode vazio (todos os campos zerados)
    struct inode empty_inode = {0};

    // Posiciona o ponteiro no local do inode que está sendo removido
    lseek(fd, sb.inode_table_start * SECTOR_SIZE + (found_idx * sizeof(struct inode)), SEEK_SET);

    // Escreve o inode vazio no local do inode removido
    if (write(fd, &empty_inode, sizeof(empty_inode)) != sizeof(empty_inode)) {
        perror("Erro ao remover inode");
    }

    // Fecha o arquivo do disco
    close(fd);
    
    // Exibe mensagem de sucesso
    printf("Removido com sucesso!\n");
}

void add_directory(const char *diskfile, const char *dirname) {
    // Abre o arquivo do disco em modo leitura/escrita (O_RDWR)
    int fd = open(diskfile, O_RDWR);

    // Se a abertura falhar, imprime uma mensagem de erro e sai da função
    if (fd < 0) {
        perror("Erro ao abrir disco");
        return;
    }

    // Declaração de um superbloco para armazenar os metadados do sistema de arquivos
    struct superblock sb;

    // Lê o superbloco do disco para validar se o arquivo representa um disco válido
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        printf("Disco inválido ou corrompido!\n");
        close(fd);
        return;
    }

    // Declara um inode para armazenar informações dos arquivos/diretórios existentes
    struct inode node;

    // Posiciona o ponteiro do arquivo no início da tabela de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE, SEEK_SET);

    // Percorre todos os inodes existentes para verificar se o diretório já existe
    for(int i = 0; i < INODES_PER_SECTOR * sb.inode_table_sectors; i++) {
        // Lê um inode do disco
        if (read(fd, &node, sizeof(node)) != sizeof(node)) {
            printf("Erro ao verificar inodes existentes\n");
            close(fd);
            return;
        }

        // Se o inode está em uso e o nome é o mesmo do diretório a ser criado, retorna erro
        if(node.is_used && strcmp(node.filename, dirname) == 0) {
            printf("Erro: Diretório/Arquivo já existe!\n");
            close(fd);
            return;
        }
    }

    // Busca um inode livre na tabela para armazenar o novo diretório
    int inode_idx = find_free_inode(fd, &sb);

    // Se não há espaço disponível para um novo inode, exibe erro e retorna
    if(inode_idx < 0) {
        printf("Sem espaço para inode!\n");
        close(fd);
        return;
    }

    // Cria um novo inode para representar o diretório
    struct inode new_inode = {
        .is_used = 1,         // Marca como ocupado
        .is_dir = 1,          // Define como diretório
        .size = 0,            // Diretório começa sem arquivos
        .index_block = 0,     // Nenhum bloco de índice é alocado para ele (desvio da especificação)
        .created = time(NULL), // Timestamp de criação
        .modified = time(NULL) // Timestamp de modificação
    };

    //  Na especificação, cada diretório  tinha um bloco inicial 
    // para armazenar suas próprias entradas. Porém não foi possivel fazer desse jeito

    // Copia o nome do diretório para o inode, garantindo que ele não ultrapasse o limite de caracteres
    strncpy(new_inode.filename, dirname, MAX_FILENAME);
    new_inode.filename[MAX_FILENAME - 1] = '\0'; // Garante terminação nula

    // Posiciona o ponteiro para o local do inode livre encontrado na tabela de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE + (inode_idx * sizeof(struct inode)), SEEK_SET);

    // Escreve o novo inode no disco
    if (write(fd, &new_inode, sizeof(new_inode)) != sizeof(new_inode)) {
        perror("Erro ao criar diretório");
    }

    // Fecha o arquivo do disco
    close(fd);

    // Exibe mensagem de sucesso
    printf("Diretório criado com sucesso!\n");
}

void list_directories(const char *diskfile) {
    // Abre o arquivo do disco em modo somente leitura (O_RDONLY)
    int fd = open(diskfile, O_RDONLY);

    // Se a abertura falhar, imprime uma mensagem de erro e retorna
    if (fd < 0) {
        perror("Erro ao abrir disco");
        return;
    }

    // Declaração de um superbloco para armazenar os metadados do sistema de arquivos
    struct superblock sb;

    // Lê o superbloco do disco para validar se o arquivo representa um disco válido
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)) {
        printf("Disco inválido ou corrompido!\n");
        close(fd);
        return;
    }

    // Imprime um cabeçalho indicando que serão listados os diretórios
    printf("\nDiretórios:\n");

    // Declaração de um inode para armazenar temporariamente os dados lidos do disco
    struct inode node;

    // Posiciona o ponteiro do arquivo no início da tabela de inodes
    lseek(fd, sb.inode_table_start * SECTOR_SIZE, SEEK_SET);

    // Percorre todos os inodes disponíveis na tabela
    for(int i = 0; i < INODES_PER_SECTOR * sb.inode_table_sectors; i++) {
        // Lê um inode do disco
        if (read(fd, &node, sizeof(node)) != sizeof(node)) {
            printf("Erro ao ler inode\n");
            break;
        }

        // Se o inode está em uso e representa um diretório, imprime seu nome
        if(node.is_used && node.is_dir) {
            printf("- %s\n", node.filename);
        }
    }

    // Fecha o arquivo do disco
    close(fd);
}

// ================================== MENU INTERATIVO ==================================
void show_menu() {
    printf("\n=== Sistema de Arquivos ===\n");
    printf("1. Criar novo disco\n");
    printf("2. Copiar arquivo para o sistema\n");
    printf("3. Copiar arquivo do sistema\n");
    printf("4. Listar conteúdo\n");
    printf("5. Remover arquivo/diretório\n");
    printf("6. Criar diretório\n");
    printf("7. Listar diretórios\n");
    printf("8. Sair\n");
    printf("Escolha: ");
}

int main() {
    // Variável para armazenar a opção escolhida pelo usuário no menu
    int choice;

    // Arrays para armazenar nomes de arquivos e discos informados pelo usuário
    char diskfile[256], src[256], dest[256];

    // Variável para armazenar o número de setores ao criar um novo disco
    int sectors;

    // Loop infinito que mantém o menu sempre ativo até que o usuário escolha sair
    while(1) {
        // Exibe o menu de opções
        show_menu();

        // Lê a opção escolhida pelo usuário
        if (scanf("%d", &choice) != 1) {
            // Limpa o buffer de entrada caso o usuário tenha digitado algo inválido
            while(getchar() != '\n');

            // Exibe uma mensagem de erro e reinicia o loop
            printf("Entrada inválida!\n");
            continue;
        }

        // Limpa o buffer de entrada para evitar problemas com entradas subsequentes
        while(getchar() != '\n');

        // Avalia a opção escolhida pelo usuário
        switch(choice) {
            case 1:
                // Criação de um novo disco
                printf("Nome do arquivo do disco: ");
                scanf("%255s", diskfile); // Lê o nome do arquivo que representará o disco

                printf("Número de setores: ");
                if (scanf("%d", &sectors) != 1) {
                    // Se o usuário digitou um valor inválido, exibe erro e reinicia o loop
                    printf("Valor inválido!\n");
                    while(getchar() != '\n');
                    continue;
                }

                // Chama a função que formata o disco
                format_disk(diskfile, sectors);
                break;
                
            case 2:
                // Copiar um arquivo do sistema de arquivos do host para o sistema de arquivos do disco
                printf("Nome do disco: ");
                scanf("%255s", diskfile); // Nome do arquivo do disco

                printf("Arquivo origem: ");
                scanf("%255s", src); // Caminho do arquivo no sistema operacional do host

                printf("Caminho destino: ");
                scanf("%255s", dest); // Nome do arquivo dentro do sistema de arquivos do disco

                // Copia o arquivo para dentro do sistema de arquivos do disco
                copy_to_fs(diskfile, src, dest);
                break;
                
            case 3:
                // Copiar um arquivo do sistema de arquivos do disco para o sistema do host
                printf("Nome do disco: ");
                scanf("%255s", diskfile); // Nome do arquivo do disco

                printf("Arquivo no sistema: ");
                scanf("%255s", src); // Nome do arquivo dentro do sistema de arquivos do disco

                printf("Caminho destino local: ");
                scanf("%255s", dest); // Caminho no sistema operacional do host para salvar o arquivo

                // Copia o arquivo do disco para o sistema operacional do host
                copy_from_fs(diskfile, src, dest);
                break;
                
            case 4:
                // Listar arquivos armazenados no disco
                printf("Nome do disco: ");
                scanf("%255s", diskfile); // Nome do arquivo do disco
                
                // Chama a função para listar os arquivos armazenados no sistema de arquivos
                list_files(diskfile);
                break;
                
            case 5:
                // Remover um arquivo ou diretório do sistema de arquivos do disco
                printf("Nome do disco: ");
                scanf("%255s", diskfile); // Nome do arquivo do disco

                printf("Arquivo a remover: ");
                scanf("%255s", src); // Nome do arquivo ou diretório a ser removido

                // Remove o arquivo/diretório do sistema de arquivos do disco
                remove_file(diskfile, src);
                break;
                
            case 6:
                // Criar um novo diretório no sistema de arquivos do disco
                printf("Nome do disco: ");
                scanf("%255s", diskfile); // Nome do arquivo do disco

                printf("Nome do diretório: ");
                scanf("%255s", src); // Nome do diretório a ser criado

                // Chama a função para criar o diretório no sistema de arquivos
                add_directory(diskfile, src);
                break;
                
            case 7:
                // Listar diretórios armazenados no sistema de arquivos do disco
                printf("Nome do disco: ");
                scanf("%255s", diskfile); // Nome do arquivo do disco

                // Chama a função para listar os diretórios dentro do sistema de arquivos do disco
                list_directories(diskfile);
                break;
                
            case 8:
                // Finalizar o programa
                printf("Saindo...\n");
                exit(0); // Encerra a execução do programa
                
            default:
                // Se o usuário digitou um número inválido, exibe uma mensagem de erro
                printf("Opção inválida!\n");
        }
    }

/* 
================================================================================
    COMENTÁRIOS ADICIONAIS: COISAS QUE TIVE QUE ALTERAR DA ESPECIFICAÇÃO
================================================================================

1. USO DE INODES EM VEZ DE TABELA DE ENTRADAS
   ---------------------------------------------------------------------------
   - A especificação define uma "Tabela de Entradas" onde cada entrada tem 32 bytes
     e armazena informações como nome, extensão, status, primeiro bloco de índice,
     tamanho e número de blocos usados.
     - No código, foi usada uma estrutura de inodes, que tem um formato diferente:
     - O nome do arquivo e a extensão são armazenados juntos em um único campo.
     - O campo de status (1 byte na especificação) foi substituído pelo `is_used` (4 bytes).
    - Um inode ocupa mais que 32 bytes, o que altera o gerenciamento da tabela.

2. SUPERBLOCO EM VEZ DE BOOT RECORD DETALHADO
   ---------------------------------------------------------------------------
   - A especificação define um "Boot Record" com vários campos específicos, como:
     - Número de bytes por bloco
     - Blocos reservados
     - Blocos da tabela de entradas
     - Blocos do diretório raiz
   - No código, foi usado um superbloco simplificado, omitindo alguns desses campos.

3. BITMAP UTILIZA 1 BYTE POR BLOCO EM VEZ DE 1 BIT
   ---------------------------------------------------------------------------
   - A especificação define um bitmap onde cada bit representa um bloco do sistema:
     - 1 = bloco ocupado
     - 0 = bloco livre
   - No código, foi utilizado 1 byte por bloco, o que gera um desperdício de espaço, porém estava dando erro quando usei 1 bit

4. NÃO HÁ SEPARAÇÃO CLARA ENTRE DIRETÓRIOS E ARQUIVOS NA ESTRUTURA DE DADOS
   ---------------------------------------------------------------------------
   - Na especificação, os diretórios são armazenados na Tabela de Entradas e possuem
     um bloco inicial e um número de blocos utilizados para guardar suas próprias entradas.
   - No código, os diretórios são apenas inodes com `is_dir = 1`, mas sem um bloco alocado
     para armazenar referências para seus arquivos.
   - Isso faz com que o código não tenha um formato de árvore real, já que diretórios
     não possuem estrutura interna para guardar suas próprias entradas.

5. REMOÇÃO DE ARQUIVOS APAGA O INODE EM VEZ DE MARCÁ-LO COMO REMOVIDO
   ---------------------------------------------------------------------------
   - Na especificação definia que, ao remover um arquivo, sua entrada na tabela de entradas
     devia ser marcada como 0xFF para indicar remoção.
   - No código, o inode do arquivo é substituído por zeros, eliminando a entrada completamente.
   - Isso impede a recuperação do arquivo, que na especificação poderia ser possível.

6. DIRETÓRIOS NÃO POSSUEM BLOCO DE ÍNDICE, APENAS FLAG `IS_DIR`
   ---------------------------------------------------------------------------
   - Na especificação, os diretórios deveriam ter um bloco inicial que referencia
     os arquivos armazenados dentro dele.
   - No código, a criação de diretórios apenas define `is_dir = 1` no inode, mas não aloca
     um bloco para armazenar suas entradas, tornando impossível armazenar arquivos dentro
     deles.

================================================================================
*/
/*  
================================================================================  
                          USO DE FERRAMENTAS GENERATIVAS  
================================================================================  

Durante o desenvolvimento deste sistema de arquivos, utilizei ferramentas  
de inteligência artificial para auxiliar em diferentes momentos do processo:  

- DeepSeek: foi utilizado quando ocorreram erros no código e eu não sabia 
  como resolvê-los. Foi usado para destravar partes críticas em que eu não sabia como prosseguir,
  principalmente na parte dos diretórios onde eu não sabia exatamente como fazer e acabei colocando na 
  especificação que ia ter.

- ChatGPT: foi utilizado exclusivamente para adicionar comentários ao código,  
  explicando sua funcionalidade e comparando a implementação com a especificação original.  

O código final é resultado de um processo  que combinou conhecimento próprio,  
ajuda de ferramentas generativas e ajustes manuais para garantir funcionalidade e coerência  
com a proposta do sistema de arquivos.  

================================================================================  
*/



    return 0;
}
