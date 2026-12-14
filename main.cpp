#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

std::string dinheiro(double valor) {
    std::ostringstream texto;
    texto << "R$ " << std::fixed << std::setprecision(2) << valor;
    return texto.str();
}

bool textoEmBranco(const std::string& texto) {
    return texto.find_first_not_of(" \t\r\n\v\f") == std::string::npos;
}

class IOperacoesCarrinho {
public:
    virtual ~IOperacoesCarrinho() = default;
    virtual bool adicionarItem(const std::string& nome, double preco, int qtd) = 0;
    virtual bool removerItem(const std::string& nome) = 0;
    virtual double consultarTotal() const = 0;
    virtual void exibirCarrinho() const = 0;
};

class IDesconto {
public:
    virtual ~IDesconto() = default;
    virtual void aplicarDesconto() = 0;
};

// Complemento ao UML: cada produto pode ter lotes com precos diferentes.
struct LoteProduto {
    double preco{};
    int quantidade{};
};

class Carrinho : public IOperacoesCarrinho {
    // Autoriza somente o controlador a registrar eventos de interacao.
    friend class Aplicacao;

private:
    // Atributos exigidos no UML, preservando nomes, tipos e visibilidade.
    std::string codigo;
    std::string cliente;
    double total{};
    std::vector<std::string> itens;
    std::vector<std::string> historico;

    // Complementos: os nomes ficam em itens; os dados de venda, neste indice.
    std::map<std::string, std::vector<LoteProduto>> detalhesProdutos;
    double subtotal{};
    double descontoPercentual{};

    double calcularTotal(double valorBruto) const {
        return valorBruto * (1.0 - descontoPercentual / 100.0);
    }

protected:
    // Escrita restrita ao dominio e ao controlador autorizado; consultas sao const.
    void registrarOperacao(const std::string& operacao) {
        historico.push_back(operacao);
    }

    bool inserirItem(const std::string& nome, double preco, int qtd) {
        if (textoEmBranco(nome) || !std::isfinite(preco) || preco <= 0 || qtd <= 0) {
            registrarOperacao("Adicao recusada: dados invalidos | " + nome + ".");
            return false;
        }
        const double acrescimo = preco * qtd;
        if (!std::isfinite(acrescimo) ||
            acrescimo > std::numeric_limits<double>::max() - subtotal) {
            registrarOperacao("Adicao recusada: valor total excedido | " + nome + ".");
            return false;
        }
        // Preparar antes de efetivar garante consistencia se uma alocacao falhar.
        auto novosItens = itens;
        auto novosDetalhes = detalhesProdutos;
        if (novosDetalhes.find(nome) == novosDetalhes.end()) {
            novosItens.push_back(nome);
        }
        novosDetalhes[nome].push_back({preco, qtd});
        registrarOperacao("Adicao realizada | " + nome + " | Quantidade: " +
                          std::to_string(qtd) + " | Unitario: " + dinheiro(preco) + ".");
        itens.swap(novosItens);
        detalhesProdutos.swap(novosDetalhes);
        subtotal += acrescimo;
        total = calcularTotal(subtotal);
        return true;
    }

    bool cabeNoLimite(int quantidade, int limite) const {
        if (quantidade <= 0 || quantidade > limite) {
            return false;
        }
        int restante = limite - quantidade;
        for (const std::string& nome : itens) {
            for (const LoteProduto& lote : detalhesProdutos.at(nome)) {
                if (lote.quantidade > restante) {
                    return false;
                }
                restante -= lote.quantidade;
            }
        }
        return true;
    }

    [[noreturn]] void recusarDesconto(const std::string& motivo) {
        registrarOperacao("Desconto recusado: " + motivo);
        throw std::domain_error(motivo);
    }

    void definirDesconto(double taxa) {
        if (!std::isfinite(taxa) || taxa <= 0 || taxa > 100) {
            throw std::invalid_argument("Taxa deve ser maior que zero e ate 100%.");
        }
        if (itens.empty()) {
            recusarDesconto("Carrinho vazio: nenhum desconto foi aplicado.");
        }
        if (descontoPercentual == taxa) {
            recusarDesconto("O desconto cadastrado ja esta ativo.");
        }
        const double novoTotal = subtotal * (1.0 - taxa / 100.0);
        if (novoTotal >= subtotal) {
            recusarDesconto("Taxa muito pequena: desconto sem efeito numerico.");
        }
        registrarOperacao("Desconto aplicado | Total: " + dinheiro(novoTotal));
        descontoPercentual = taxa;
        total = novoTotal;
    }

    void exibirResumo(const std::string& tipo) const {
        std::cout << "\n" << tipo << " | Codigo: " << codigo
                  << " | Cliente: " << cliente << '\n';
        if (itens.empty()) {
            std::cout << "Carrinho vazio.\n";
        }
        for (const std::string& nome : itens) {
            for (const LoteProduto& lote : detalhesProdutos.at(nome)) {
                std::cout << nome << " | Quantidade: " << lote.quantidade
                          << " | Unitario: " << dinheiro(lote.preco)
                          << " | Subtotal: " << dinheiro(lote.preco * lote.quantidade) << '\n';
            }
        }
        std::cout << "Subtotal: " << dinheiro(subtotal)
                  << "\nDesconto: " << descontoPercentual << "%"
                  << "\nTotal: " << dinheiro(consultarTotal()) << '\n';
    }

public:
    Carrinho(std::string codigoInicial, std::string clienteInicial)
        : codigo(std::move(codigoInicial)), cliente(std::move(clienteInicial)) {
        if (textoEmBranco(codigo) || textoEmBranco(cliente)) {
            throw std::invalid_argument("Codigo e cliente sao obrigatorios.");
        }
        registrarOperacao("Carrinho cadastrado: " + codigo + " | Cliente: " + cliente + ".");
    }
    ~Carrinho() override = default;
    const std::string& getCodigo() const { return codigo; }
    bool adicionarItem(const std::string& nome, double preco, int qtd) override = 0;
    void exibirCarrinho() const override = 0;

    bool removerItem(const std::string& nome) override {
        if (detalhesProdutos.find(nome) == detalhesProdutos.end()) {
            registrarOperacao("Remocao recusada: produto nao encontrado | " + nome + ".");
            return false;
        }
        auto novosItens = itens;
        auto novosDetalhes = detalhesProdutos;
        novosItens.erase(std::remove(novosItens.begin(), novosItens.end(), nome), novosItens.end());
        novosDetalhes.erase(nome);
        double novoSubtotal{};
        for (const std::string& produto : novosItens) {
            for (const LoteProduto& lote : novosDetalhes.at(produto)) {
                novoSubtotal += lote.preco * lote.quantidade;
            }
        }
        registrarOperacao("Produto removido: " + nome + ".");
        itens.swap(novosItens);
        detalhesProdutos.swap(novosDetalhes);
        subtotal = novoSubtotal;
        if (itens.empty()) {
            descontoPercentual = 0;
        }
        total = calcularTotal(subtotal);
        return true;
    }
    double consultarTotal() const override { return total; }

    const std::vector<std::string>& consultarHistorico() const { return historico; }
    void exibirHistorico() const {
        for (const std::string& operacao : historico) {
            std::cout << operacao << '\n';
        }
    }
};

class CarrinhoComum final : public Carrinho {
private:
    int limiteItens{};
public:
    CarrinhoComum(std::string codigoInicial, std::string clienteInicial, int limite)
        : Carrinho(std::move(codigoInicial), std::move(clienteInicial)), limiteItens(limite) {
        if (limite <= 0) {
            throw std::invalid_argument("Limite deve ser positivo.");
        }
    }
    bool adicionarItem(const std::string& nome, double preco, int qtd) override {
        if (!cabeNoLimite(qtd, limiteItens)) {
            registrarOperacao("Adicao recusada: quantidade invalida ou limite excedido | " + nome + ".");
            return false;
        }
        return inserirItem(nome, preco, qtd);
    }
    void exibirCarrinho() const override {
        exibirResumo("Carrinho comum");
        std::cout << "Limite de unidades: " << limiteItens << '\n';
    }
};

class CarrinhoPremium final : public Carrinho, public IDesconto {
private:
    double taxaDesconto{};
public:
    CarrinhoPremium(std::string codigoInicial, std::string clienteInicial, double taxa)
        : Carrinho(std::move(codigoInicial), std::move(clienteInicial)), taxaDesconto(taxa) {
        if (!std::isfinite(taxa) || taxa <= 0 || taxa > 100) {
            throw std::invalid_argument("Taxa deve ser maior que zero e ate 100%.");
        }
    }
    bool adicionarItem(const std::string& nome, double preco, int qtd) override {
        return inserirItem(nome, preco, qtd);
    }
    void aplicarDesconto() override { definirDesconto(taxaDesconto); }
    void exibirCarrinho() const override {
        exibirResumo("Carrinho premium");
        std::cout << "Taxa cadastrada: " << taxaDesconto << "%\n";
    }
};

class FimDaEntrada final : public std::exception {};

class Aplicacao {
private:
    std::vector<std::unique_ptr<Carrinho>> carrinhos_;
    std::vector<std::string> historico_;

    // Ponteiro observador: a propriedade continua nos unique_ptr.
    Carrinho* carrinhoSelecionado_{};

    void registrar(const std::string& mensagem) {
        historico_.push_back(mensagem);
        if (carrinhoSelecionado_) {
            carrinhoSelecionado_->registrarOperacao(mensagem);
        }
    }
    void informar(const std::string& mensagem) {
        registrar(mensagem);
        std::cout << mensagem << '\n';
    }
    // A mutacao ja foi registrada pelo dominio no historico individual.
    void informarGlobal(const std::string& mensagem) {
        historico_.push_back(mensagem);
        std::cout << mensagem << '\n';
    }
    std::string lerTexto(const std::string& pergunta) {
        for (;;) {
            std::cout << pergunta;
            std::string linha;
            if (!std::getline(std::cin, linha)) {
                throw FimDaEntrada{};
            }
            const auto inicio = linha.find_first_not_of(" \t\r\n\v\f");
            if (inicio != std::string::npos) {
                return linha.substr(inicio, linha.find_last_not_of(" \t\r\n\v\f") - inicio + 1);
            }
            informar("Entrada invalida: texto vazio (" + pergunta + ").");
        }
    }
    template <typename T, typename Predicado>
    T lerNumero(const std::string& pergunta, Predicado valido) {
        for (;;) {
            const std::string linha = lerTexto(pergunta);
            std::istringstream entrada(linha);
            T valor{};
            if (entrada >> valor) {
                entrada >> std::ws;
                if (entrada.eof() && std::isfinite(static_cast<double>(valor)) && valido(valor)) {
                    return valor;
                }
            }
            informar("Entrada numerica invalida: " + linha + " (" + pergunta + ").");
        }
    }
    Carrinho* buscarCarrinho(const std::string& codigo) const {
        for (const auto& carrinho : carrinhos_) {
            if (carrinho->getCodigo() == codigo) {
                return carrinho.get();
            }
        }
        return nullptr;
    }
    Carrinho* selecionarCarrinho() {
        const std::string codigo = lerTexto("Codigo do carrinho: ");
        Carrinho* carrinho = buscarCarrinho(codigo);
        if (!carrinho) {
            informar("Carrinho inexistente: " + codigo + ".");
        }
        carrinhoSelecionado_ = carrinho;
        return carrinho;
    }
    void cadastrar() {
        const int tipo = lerNumero<int>("Tipo (1 comum, 2 premium): ",
                                       [](int n) { return n == 1 || n == 2; });
        const std::string codigo = lerTexto("Codigo: ");
        if (buscarCarrinho(codigo)) {
            informar("Cadastro recusado: codigo duplicado " + codigo + ".");
            return;
        }
        const std::string cliente = lerTexto("Nome completo do cliente: ");
        if (tipo == 1) {
            const int limite = lerNumero<int>("Limite de unidades: ", [](int n) { return n > 0; });
            carrinhos_.push_back(std::make_unique<CarrinhoComum>(codigo, cliente, limite));
        } else {
            const double taxa = lerNumero<double>("Desconto em % (5 para 5%): ",
                [](double n) { return n > 0 && n <= 100; });
            carrinhos_.push_back(std::make_unique<CarrinhoPremium>(codigo, cliente, taxa));
        }
        carrinhoSelecionado_ = carrinhos_.back().get();
        informarGlobal("Carrinho cadastrado: " + codigo + " | Cliente: " + cliente + ".");
    }
    void adicionar() {
        Carrinho* carrinho = selecionarCarrinho();
        if (!carrinho) { return; }
        const std::string nome = lerTexto("Nome do produto: ");
        const double preco = lerNumero<double>("Preco unitario (use ponto decimal): ",
                                               [](double n) { return n > 0; });
        const int qtd = lerNumero<int>("Quantidade: ", [](int n) { return n > 0; });
        const bool sucesso = carrinho->adicionarItem(nome, preco, qtd);
        informarGlobal("Carrinho " + carrinho->getCodigo() + ": " +
                 (sucesso ? "adicao realizada" : "adicao recusada (limite ou valor total excedido)") +
                 " | " + nome + " | Quantidade: " + std::to_string(qtd) +
                 " | Unitario: " + dinheiro(preco) + ".");
    }
    void remover() {
        Carrinho* carrinho = selecionarCarrinho();
        if (!carrinho) { return; }
        const std::string nome = lerTexto("Produto a remover (todas as unidades): ");
        informarGlobal("Carrinho " + carrinho->getCodigo() + ": " +
                 (carrinho->removerItem(nome) ? "produto removido: " : "produto nao encontrado: ") + nome + ".");
    }
    void consultar() {
        const Carrinho* carrinho = selecionarCarrinho();
        if (carrinho) {
            informar("Carrinho " + carrinho->getCodigo() + " | Total: " + dinheiro(carrinho->consultarTotal()));
        }
    }
    void exibir() {
        const Carrinho* carrinho = selecionarCarrinho();
        if (carrinho) {
            carrinho->exibirCarrinho();
            registrar("Exibicao do carrinho " + carrinho->getCodigo() + ".");
        }
    }
    void descontar() {
        Carrinho* carrinho = selecionarCarrinho();
        if (!carrinho) { return; }
        auto* desconto = dynamic_cast<IDesconto*>(carrinho);
        if (!desconto) {
            informar("Desconto recusado: carrinho comum " + carrinho->getCodigo() + ".");
            return;
        }
        try {
            desconto->aplicarDesconto();
            informarGlobal("Desconto aplicado ao carrinho " + carrinho->getCodigo() +
                     " | Total: " + dinheiro(carrinho->consultarTotal()));
        } catch (const std::domain_error& erro) {
            informarGlobal("Carrinho " + carrinho->getCodigo() + ": " + erro.what());
        }
    }
    void exibirHistoricoDoCarrinho() {
        const Carrinho* carrinho = selecionarCarrinho();
        if (carrinho) {
            registrar("Consulta do historico do carrinho " + carrinho->getCodigo() + ".");
            std::cout << "\nHistorico do carrinho " << carrinho->getCodigo() << ":\n";
            carrinho->exibirHistorico();
        }
    }
    void exibirHistorico() {
        registrar("Consulta do historico global.");
        std::cout << "\nHistorico global:\n";
        for (const std::string& operacao : historico_) {
            std::cout << operacao << '\n';
        }
    }
public:
    void executar() {
        registrar("Sistema iniciado.");
        try {
            for (;;) {
                std::cout << "\n1 Cadastrar carrinho\n2 Adicionar produto\n3 Remover produto\n"
                             "4 Consultar total\n5 Exibir carrinho\n6 Aplicar desconto\n"
                             "7 Exibir historico global\n8 Exibir historico do carrinho\n0 Sair\n";
                carrinhoSelecionado_ = nullptr;
                const int opcao = lerNumero<int>("Opcao: ", [](int) { return true; });
                registrar("Opcao selecionada: " + std::to_string(opcao) + ".");
                switch (opcao) {
                    case 0: informar("Sistema encerrado."); return;
                    case 1: cadastrar(); break;
                    case 2: adicionar(); break;
                    case 3: remover(); break;
                    case 4: consultar(); break;
                    case 5: exibir(); break;
                    case 6: descontar(); break;
                    case 7: exibirHistorico(); break;
                    case 8: exibirHistoricoDoCarrinho(); break;
                    default: informar("Opcao invalida."); break;
                }
            }
        } catch (const FimDaEntrada&) {
            informar("Entrada encerrada. Sistema finalizado.");
        }
    }
};

int main() {
    try {
        Aplicacao aplicacao;
        aplicacao.executar();
    } catch (const std::exception& erro) {
        std::cerr << "Nao foi possivel continuar: " << erro.what() << '\n';
        return 1;
    }
    return 0;
}
