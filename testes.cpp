#define main mainDaAplicacao
#include "main.cpp"
#undef main
#include <cassert>
#include <type_traits>

int main() {
    CarrinhoComum comum("C1", "Maria Silva", 3);
    IOperacoesCarrinho& operacoes = comum;
    assert(operacoes.adicionarItem("Livro", 25, 2));
    assert(!operacoes.adicionarItem("Caneta", 5, 2));
    assert(!operacoes.adicionarItem("Invalido", -1, 1));
    assert(!operacoes.adicionarItem("Invalido", 1, 0));
    assert(!operacoes.adicionarItem("Invalido", std::numeric_limits<double>::infinity(), 1));
    assert(comum.consultarTotal() == 50);
    assert(!comum.removerItem("Ausente"));
    assert(comum.removerItem("Livro"));
    assert(comum.consultarTotal() == 0);
    assert(dynamic_cast<IDesconto*>(&operacoes) == nullptr);

    CarrinhoPremium premium("P1", "Jose Santos", 10);
    bool recusou = false;
    try { premium.aplicarDesconto(); }
    catch (const std::domain_error&) { recusou = true; }
    assert(recusou);
    assert(premium.adicionarItem("Livro", 100, 5));
    IDesconto& desconto = premium;
    desconto.aplicarDesconto();
    assert(premium.consultarTotal() == 450);
    recusou = false;
    try { desconto.aplicarDesconto(); }
    catch (const std::domain_error&) { recusou = true; }
    assert(recusou);
    assert(premium.consultarTotal() == 450);
    assert(premium.adicionarItem("Livro", 50, 2));
    assert(premium.consultarTotal() == 540);
    assert(premium.removerItem("Livro"));
    assert(premium.consultarTotal() == 0);
    assert(premium.adicionarItem("Novo", 100, 1));
    assert(premium.consultarTotal() == 100);
    const Carrinho& consulta = premium;
    assert(consulta.consultarTotal() == consulta.consultarTotal());
    // Validacao tambem deve funcionar ao usar as classes sem o menu.
    assert(!comum.adicionarItem("   ", 1, 1));
    recusou = false;
    try { CarrinhoComum invalido(" ", "Cliente", 1); }
    catch (const std::invalid_argument&) { recusou = true; }
    assert(recusou);
    recusou = false;
    try { CarrinhoPremium invalido("P", "Cliente", 101); }
    catch (const std::invalid_argument&) { recusou = true; }
    assert(recusou);

    CarrinhoComum limiteMaximo("MAX", "Cliente", std::numeric_limits<int>::max());
    assert(limiteMaximo.adicionarItem("Produto", 1, std::numeric_limits<int>::max()));
    assert(!limiteMaximo.adicionarItem("Extra", 1, 1));
    assert(limiteMaximo.removerItem("Produto"));
    assert(limiteMaximo.adicionarItem("Outro", 1, 1));

    CarrinhoPremium valoresGrandes("G", "Cliente", 100);
    const double maximo = std::numeric_limits<double>::max();
    assert(!valoresGrandes.adicionarItem("Overflow", maximo, 2));
    assert(valoresGrandes.consultarTotal() == 0);
    assert(valoresGrandes.adicionarItem("Grande", maximo, 1));
    assert(!valoresGrandes.adicionarItem("Outro grande", maximo, 1));
    assert(std::isfinite(valoresGrandes.consultarTotal()));
    valoresGrandes.aplicarDesconto();
    assert(valoresGrandes.consultarTotal() == 0);

    CarrinhoPremium taxaMinima("MIN", "Cliente", 1e-300);
    assert(taxaMinima.adicionarItem("Produto", 100, 1));
    recusou = false;
    try { taxaMinima.aplicarDesconto(); }
    catch (const std::domain_error&) { recusou = true; }
    assert(recusou);
    assert(taxaMinima.consultarTotal() == 100);

    CarrinhoPremium duplicados("D", "Cliente", 5);
    assert(duplicados.adicionarItem("A", 10, 2));
    assert(duplicados.adicionarItem("B", 3, 1));
    assert(duplicados.adicionarItem("A", 20, 1));
    assert(duplicados.removerItem("A"));
    assert(duplicados.consultarTotal() == 3);
    assert(!duplicados.removerItem("A"));
    const auto historicoAntes = premium.consultarHistorico();
    const double totalAntes = premium.consultarTotal();
    std::ostringstream captura;
    auto* saidaOriginal = std::cout.rdbuf(captura.rdbuf());
    premium.exibirCarrinho();
    premium.exibirHistorico();
    std::cout.rdbuf(saidaOriginal);
    assert(premium.consultarHistorico() == historicoAntes);
    assert(premium.consultarTotal() == totalAntes);
    assert(captura.str().find("Carrinho cadastrado: P1") != std::string::npos);
    // O historico de mutacoes independe da Aplicacao e do menu.
    CarrinhoComum auditado("AUD", "Cliente", 1);
    assert(auditado.consultarHistorico().size() == 1); // cadastro
    assert(auditado.adicionarItem("A", 10, 1));
    assert(auditado.consultarHistorico().size() == 2);
    assert(!auditado.adicionarItem("B", 10, 1));
    assert(auditado.consultarHistorico().size() == 3);
    assert(!auditado.removerItem("Ausente"));
    assert(auditado.consultarHistorico().size() == 4);
    assert(auditado.removerItem("A"));
    assert(auditado.consultarHistorico().size() == 5);
    const auto eventos = auditado.consultarHistorico();
    assert(auditado.consultarTotal() == 0);
    assert(auditado.consultarHistorico() == eventos);

    CarrinhoPremium descontoAuditado("DA", "Cliente", 10);
    recusou = false;
    try { descontoAuditado.aplicarDesconto(); }
    catch (const std::domain_error&) { recusou = true; }
    assert(recusou);
    assert(descontoAuditado.consultarHistorico().size() == 2);
    assert(descontoAuditado.adicionarItem("A", 100, 1));
    descontoAuditado.aplicarDesconto();
    assert(descontoAuditado.consultarHistorico().size() == 4);
    assert(descontoAuditado.consultarHistorico().back().find("R$ 90.00") != std::string::npos);
    recusou = false;
    try { descontoAuditado.aplicarDesconto(); }
    catch (const std::domain_error&) { recusou = true; }
    assert(recusou);
    assert(descontoAuditado.consultarHistorico().size() == 5);
    assert(descontoAuditado.consultarTotal() == 90);
    static_assert(std::is_abstract_v<Carrinho>);
    static_assert(std::has_virtual_destructor_v<IOperacoesCarrinho>);
    static_assert(std::has_virtual_destructor_v<IDesconto>);
    std::cout << "Testes das regras aprovados.\n";
}
