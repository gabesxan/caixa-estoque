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

/* Inicializa o histórico e monta os caminhos dos arquivos append:
 *   - movimentos: "<estoque>.movimentos.csv"
 *   - vendas: "<vendas>" se informado, ou "<estoque>.vendas.csv" se NULL.
 * Parâmetros: historico (memória do chamador), estoque e vendas (opcional).
 * Retorno: RES_OK ou RES_INVALIDO (caminho longo demais ou colisão de nomes). */
Resultado historico_iniciar(Historico *historico, const char *estoque, const char *vendas);

/* Recarrega vendas completas (blocos V/I/F) na pilha e os últimos 50 eventos
 * na fila circular. Arquivos ausentes (ENOENT) contam como históricos vazios.
 * Posse: vendas carregadas passam a pertencer à pilha.
 * Retorno: RES_OK, RES_SEM_MEMORIA ou RES_ERRO_ARQUIVO. */
Resultado historico_carregar(Historico *historico, PilhaVendas *vendas, FilaMovimentos *movimentos);

/* Garante capacidade no vetor dinâmico pendentes para mais "n" eventos ANTES
 * de alterar o estado, usando realloc (custo amortizado O(1), pior caso O(n)).
 * Posse: historico é dono do vetor pendentes.
 * Retorno: RES_OK, RES_INVALIDO (overflow) ou RES_SEM_MEMORIA (vetor antigo preservado). */
Resultado historico_reservar(Historico *historico, size_t n);

/* Copia "*movimento" para o espaço já reservado em pendentes e atribui o
 * próximo id sequencial. Não aloca memória e não retorna valor. Custo O(1). */
void historico_registrar(Historico *historico, const Movimento *movimento);

/* Anexa no arquivo de vendas as vendas ainda não gravadas (em ordem cronológica),
 * confere fflush/ferror/fclose e só então atualiza ultima_venda_gravada.
 * Retorno: RES_OK, RES_SEM_MEMORIA ou RES_ERRO_ARQUIVO. */
Resultado historico_salvar_vendas(Historico *historico, const PilhaVendas *vendas);

/* Anexa no arquivo de movimentos todos os eventos em pendentes, confere
 * fflush/ferror/fclose e só então zera historico->quantidade.
 * Retorno: RES_OK ou RES_ERRO_ARQUIVO. */
Resultado historico_salvar_movimentos(Historico *historico);

/* Libera o vetor dinâmico pendentes com free e zera quantidade/capacidade.
 * Não mexe em vendas nem na fila circular. Sem retorno. */
void historico_liberar(Historico *historico);
#endif
