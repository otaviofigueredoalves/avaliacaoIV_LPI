# Avaliação IV — Carrinho de compras

Solução C++17 baseada no PDF `Avaliação IV - Sala de Aula.pdf`. O arquivo para entrega é `main.cpp`.

## Compilar e executar

No terminal, dentro desta pasta:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror main.cpp -o carrinho
./carrinho
```

Preços usam ponto decimal (`19.90`). Para desconto de 5%, digite `5`. Nomes aceitam espaços.

## Correspondência com o UML

| Elemento do UML | Implementação |
| --- | --- |
| IOperacoesCarrinho | Interface com adicionarItem, removerItem, consultarTotal e exibirCarrinho puramente virtuais |
| IDesconto | Interface com aplicarDesconto puramente virtual e retorno void |
| Carrinho abstrata | Implementa IOperacoesCarrinho; adicionarItem e exibirCarrinho permanecem abstratos |
| codigo: string | Atributo privado codigo |
| cliente: string | Atributo privado cliente |
| total: double | Atributo privado total, atualizado nas mutações |
| itens: vector<string> | Atributo privado itens, com os nomes dos produtos |
| historico: vector<string> | Atributo privado historico, com eventos associados ao carrinho |
| CarrinhoComum | Herda Carrinho, mantém limiteItens: int privado e sobrescreve adição e exibição |
| CarrinhoPremium | Herda Carrinho e IDesconto, mantém taxaDesconto: double privado, sobrescreve adição, exibição e desconto |

`const` nas consultas e referências constantes nos parâmetros de texto são complementos de C++ que preservam o significado e os retornos das operações do UML. Todas as interfaces têm destrutor virtual.

## Complementos de arquitetura

- `LoteProduto` e `detalhesProdutos`: guardam preço e quantidade associados aos nomes de `itens`. Permitem lotes do mesmo produto com preços diferentes sem substituir o atributo do UML.
- `subtotal` e `descontoPercentual`: permitem atualizar `total` após adições e remoções, sem acumular descontos.
- `Aplicacao`: concentra menu, entrada validada, mensagens e histórico global. Os métodos do domínio registram os resultados das mutações no histórico individual. O main apenas inicia o sistema e trata falhas inesperadas.
- Histórico global: complementa o histórico individual e registra inclusive erros sem carrinho associado.
- `registrarOperacao`: método protegido, acessível às subclasses e à classe amiga `Aplicacao`; não faz parte da API pública. É usada pelo domínio para registrar cadastro, adições, remoções e descontos, inclusive recusas, sem depender do menu. A aplicação a utiliza apenas para acrescentar eventos de interação e consultas. Resultados de mutações já registrados no domínio são enviados somente ao histórico global, evitando duplicação. As consultas do carrinho não alteram atributos nem registram a si mesmas.
- `exibirHistorico() const`: percorre os eventos por referência constante. Opção 7 exibe histórico global; opção 8, individual.
- `unique_ptr`: mantém a propriedade dos carrinhos e libera memória automaticamente. O ponteiro de seleção apenas observa um objeto já pertencente à coleção e é reiniciado a cada operação.
- Inserção e remoção preparam as coleções antes de efetivar a alteração, evitando deixar nomes e dados de venda inconsistentes se uma alocação falhar.
- `dynamic_cast<IDesconto*>`: verifica a capacidade de desconto pela interface.

## Validações e decisões de funcionamento

1. Todas as leituras usam getline. Números são analisados em fluxo separado, com valor inicializado e exigência de consumir toda a linha. Texto em campo numérico, excesso de caracteres, overflow, valores não finitos e campos vazios são recusados. Fim da entrada encerra o programa sem laço infinito.
2. Códigos duplicados e nomes compostos apenas de espaços são recusados. Os códigos aceitam letras porque o UML define string.
3. Preço e quantidade devem ser positivos. Limite deve ser positivo; taxa deve estar no intervalo (0, 100].
4. O limite do comum conta a soma das quantidades. O premium não possui esse limite.
5. Adicionar novamente um nome inclui outro lote. Remover por nome exclui todos os lotes desse nome, com comparação exata, incluindo maiúsculas.
6. O desconto é ativado pela opção 6. Usa a taxa cadastrada, não acumula em chamadas repetidas e permanece ativo nas adições e remoções. Esvaziar o carrinho desativa o desconto.
7. Carrinho vazio e taxa tão pequena que não altera o total causam recusa do desconto.
8. Preços, totais e mensagens de histórico usam formatação monetária de duas casas. A interface usa double conforme o PDF, com as limitações usuais de representação binária.
9. O histórico é mantido em memória durante a execução; persistência em arquivo não foi solicitada.

O enunciado não define se o limite conta linhas ou unidades nem se descontos se acumulam. As decisões acima tornam esses comportamentos explícitos.

## Verificação

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror testes.cpp -o testes
./testes
```

Compile os testes sem `-DNDEBUG`. Os testes em C++ verificam as regras dos carrinhos, extremos numéricos, overflow, descontos, remoções, preservação das consultas e registro de alterações e recusas no histórico individual, inclusive em chamadas diretas às classes.

Para verificar manualmente a entrada pelo menu, execute `./carrinho` e tente letras em campos numéricos, campos vazios, quantidades negativas, taxa maior que 100%, código duplicado e carrinho inexistente. O programa deve recusar a entrada ou operação e permitir continuar. O fim da entrada deve encerrar o sistema sem laço infinito.

A cópia das coleções nas mutações é uma escolha de simplicidade para garantir consistência em falhas de alocação. Tem custo proporcional ao conteúdo do carrinho e é adequada ao escopo acadêmico; não é uma otimização para grandes volumes.
