/* contexto.h — estado explícito passado entre controllers; sem globais. */
#ifndef CONTEXTO_H
#define CONTEXTO_H
#include "model/caixa.h"
#include "model/persistencia.h"
#include "http/servidor.h"

typedef struct Contexto {
    Estoque estoque;
    Carrinho carrinho;
    PilhaVendas vendas;
    FilaMovimentos movimentos;
    const char *arquivo_csv; /* Emprestado de argv ou literal de main. */
} Contexto;

/* Inicializa modelos e caminho emprestado; sem retorno. */
void contexto_iniciar(Contexto *contexto, const char *arquivo_csv);
/* Tenta salvar cópia CSV; falha apenas emite aviso, preservando a operação. */
void contexto_salvar(const Contexto *contexto);
/* Libera referências antes dos produtos e vendas; sem retorno. */
void contexto_liberar(Contexto *contexto);
/* Lê inteiro obrigatório ou padrão se opcional; devolve resultado da validação. */
Resultado campo_inteiro(const char *corpo, const char *nome, int opcional, int padrao, int *saida);
#endif
