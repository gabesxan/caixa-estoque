/* resultado.c — mensagens compartilhadas de erro e sucesso do domínio. */
#include "resultado.h"

/* Converte resultado em mensagem portuguesa; desconhecidos têm texto genérico. */
const char *resultado_mensagem(Resultado resultado)
{
    switch (resultado) {
    case RES_OK: return "Operação concluída";
    case RES_NAO_ENCONTRADO: return "Produto ou item não encontrado";
    case RES_DUPLICADO: return "Código de produto já cadastrado";
    case RES_INVALIDO: return "Dados inválidos";
    case RES_SEM_ESTOQUE: return "Estoque insuficiente";
    case RES_SEM_MEMORIA: return "Memória insuficiente";
    case RES_EM_USO: return "Produto está no carrinho";
    case RES_CARRINHO_VAZIO: return "Carrinho vazio";
    case RES_PAGAMENTO_INSUFICIENTE: return "Pagamento insuficiente";
    case RES_ERRO_ARQUIVO: return "Erro ao acessar arquivo";
    case RES_EAN_INVALIDO: return "Código de barras inválido (dígito verificador não confere)";
    case RES_PAGAMENTO_PENDENTE: return "Tem um pagamento em andamento";
    case RES_SEM_PAGAMENTO_PENDENTE: return "Não há pagamento pendente";
    case RES_AGUARDANDO_ATENDENTE: return "Tem item +18 no cupom — chame o atendente";
    default: return "Resultado desconhecido";
    }
}
