/*
 * persistencia.h — MODEL: grava e lê o estoque em arquivo CSV.
 *
 * Formato (separador ';', uma linha por produto, com cabeçalho):
 *   codigo;nome;preco_centavos;quantidade;estoque_minimo
 *   7891000100103;Água mineral 500ml;250;40;10
 *
 * Vendas, carrinho e movimentações ficam só na memória (somem ao
 * reiniciar a API) para manter o projeto pequeno.
 */
#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "produto.h"

/* Lê o arquivo e insere os produtos válidos na lista (linhas inválidas
 * são ignoradas com aviso em stderr). RES_ERRO_ARQUIVO se não abrir. */
Resultado persistencia_carregar(Estoque *estoque, const char *caminho);

/* Grava num arquivo temporário e depois renomeia por cima do original,
 * para nunca deixar o arquivo pela metade se o programa cair. */
Resultado persistencia_salvar(const Estoque *estoque, const char *caminho);

#endif /* PERSISTENCIA_H */
