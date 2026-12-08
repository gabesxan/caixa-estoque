/*
 * persistencia.h — MODEL: grava e lê o estoque em arquivo CSV.
 *
 * Formato (separador ';', uma linha por produto, com cabeçalho):
 *   codigo;nome;preco_centavos;quantidade;estoque_minimo;custo_centavos;restrito_idade
 *   7891000100103;Água mineral 500ml;250;40;10;160;0
 *
 * restrito_idade: 1 = produto +18 (pede atendente no caixa), 0 = livre.
 * Arquivos ANTIGOS continuam sendo lidos: com 6 colunas o restrito fica 0;
 * com 5 colunas o custo também fica 0 ("não informado"). A gravação sempre
 * usa as 7 colunas.
 *
 * Este arquivo guarda só o estoque. Vendas e eventos têm arquivos próprios
 * (model/historico.h); o carrinho e o chamado de atendente ficam só na memória.
 */
#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "produto.h"

/* Lê o arquivo CSV e insere os produtos válidos na lista "estoque" (linhas
 * inválidas ou duplicadas são ignoradas com aviso em stderr).
 * Posse: cada Produto alocado e inserido passa a pertencer a "estoque".
 * Parâmetros: estoque e caminho do CSV.
 * Retorno: RES_OK, RES_ERRO_ARQUIVO (não abriu ou erro de leitura) ou RES_SEM_MEMORIA. */
Resultado persistencia_carregar(Estoque *estoque, const char *caminho);

/* Grava todo o estoque (7 colunas) em "<caminho>.tmp" e renomeia por cima
 * do original, para nunca deixar o arquivo pela metade se o programa cair.
 * Parâmetros: estoque (somente leitura) e caminho de destino.
 * Retorno: RES_OK ou RES_ERRO_ARQUIVO (apaga o .tmp em caso de falha). */
Resultado persistencia_salvar(const Estoque *estoque, const char *caminho);

#endif /* PERSISTENCIA_H */
