/* historico.h — MODEL: arquivos append e eventos ainda não gravados.
 * A fila de 50 é só uma visão; o vetor pendente não descarta eventos no disco cheio. */
#ifndef HISTORICO_H
#define HISTORICO_H
#include <stddef.h>
#include "venda.h"
#include "movimentacao.h"

#define TAM_CAMINHO_HISTORICO 4096
typedef struct {
    long long id;
    Movimento movimento;
} Evento;

typedef struct {
    char arquivo_vendas[TAM_CAMINHO_HISTORICO];
    char arquivo_movimentos[TAM_CAMINHO_HISTORICO];
    int ultima_venda_gravada;
    long long proximo_evento;
    Evento *pendentes; /* Vetor próprio, reservado ANTES de efetivar uma operação. */
    size_t quantidade;
    size_t capacidade;
} Historico;

/* Inicia o histórico; caminhos derivados são <estoque>.vendas.csv e .movimentos.csv. */
Resultado historico_iniciar(Historico *historico, const char *estoque, const char *vendas);
/* Recarrega vendas completas e últimos 50 eventos; ausentes são históricos vazios. */
Resultado historico_carregar(Historico *historico, PilhaVendas *vendas, FilaMovimentos *movimentos);
/* Reserva espaço para n eventos antes da mutação; retorna SEM_MEMORIA/INVALIDO em falha. */
Resultado historico_reservar(Historico *historico, size_t n);
/* Adiciona cópia no espaço já reservado, atribuindo id sequencial; sem retorno. */
void historico_registrar(Historico *historico, const Movimento *movimento);
/* Anexa pendências, confere fflush/ferror/fclose e só então avança cursores. */
Resultado historico_salvar_vendas(Historico *historico, const PilhaVendas *vendas);
Resultado historico_salvar_movimentos(Historico *historico);
/* Libera o vetor de eventos pendentes recebido; sem retorno. */
void historico_liberar(Historico *historico);
#endif
