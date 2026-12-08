/* contexto.h — estado explícito passado entre controllers; sem globais. */
#ifndef CONTEXTO_H
#define CONTEXTO_H
#include "model/caixa.h"
#include "model/persistencia.h"
#include "model/historico.h"
#include "model/pagamento.h"
#include "http/servidor.h"

typedef struct Contexto {
    Estoque estoque;
    Carrinho carrinho;
    Pagamento pagamento; /* Estado da simulação, sem recurso externo. */
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    Historico historico;
    int gravacao_ok;
    int caminhos_ok;
    const char *arquivo_csv; /* Emprestado de argv ou literal de main. */
} Contexto;

/* Inicializa modelos e caminho emprestado; sem retorno. */
void contexto_iniciar(Contexto *contexto, const char *arquivo_csv);
/* Tenta salvar cópia CSV; falha apenas emite aviso, preservando a operação. */
void contexto_salvar(Contexto *contexto);
/* Reserva antes da mutação para não perder evento por falta de memória. */
Resultado contexto_reservar_eventos(Contexto *contexto, size_t quantidade);
/* Registra na visão circular e no vetor pendente já reservado; sem retorno. */
void contexto_registrar(Contexto *contexto, TipoMovimento tipo, const Produto *produto, int quantidade);
/* Copia eventos da venda; o model já atualizou a fila circular. */
void contexto_registrar_venda(Contexto *contexto, const Venda *venda);
/* Libera referências antes dos produtos e vendas; sem retorno. */
void contexto_liberar(Contexto *contexto);
/* Lê inteiro obrigatório ou padrão se opcional; devolve resultado da validação. */
Resultado campo_inteiro(const char *corpo, const char *nome, int opcional, int padrao, int *saida);
#endif
