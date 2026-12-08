/*
 * resultado.h — Códigos de retorno compartilhados por todas as camadas.
 *
 * Em C não existem exceções. Por isso, toda função que pode falhar
 * devolve um "Resultado" e quem chamou decide o que fazer com ele.
 */
#ifndef RESULTADO_H
#define RESULTADO_H

typedef enum {
    RES_OK = 0,                 /* deu tudo certo                              */
    RES_NAO_ENCONTRADO,         /* produto ou item não existe                  */
    RES_DUPLICADO,              /* já existe um produto com esse código        */
    RES_INVALIDO,               /* dado de entrada fora das regras             */
    RES_SEM_ESTOQUE,            /* quantidade pedida maior que a disponível    */
    RES_SEM_MEMORIA,            /* malloc devolveu NULL                        */
    RES_EM_USO,                 /* produto está no carrinho, não pode remover  */
    RES_CARRINHO_VAZIO,         /* tentou pagar sem itens                      */
    RES_PAGAMENTO_INSUFICIENTE, /* dinheiro recebido menor que o total         */
    RES_ERRO_ARQUIVO,           /* falha ao ler ou gravar o arquivo de dados   */
    RES_EAN_INVALIDO,           /* código de 8 ou 13 dígitos com DV errado     */
    RES_PAGAMENTO_PENDENTE,     /* carrinho travado aguardando simulação      */
    RES_SEM_PAGAMENTO_PENDENTE, /* transição exige um pagamento pendente    */
    RES_AGUARDANDO_ATENDENTE   /* item +18 ainda não liberado pelo atendente */
} Resultado;

/* Converte o código Resultado em mensagem literal estática em português
 * (ou "Resultado desconhecido" se fora do enum). Não liberar o ponteiro. */
const char *resultado_mensagem(Resultado resultado);

#endif /* RESULTADO_H */
